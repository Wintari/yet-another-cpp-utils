#include <yautils/allocators/arena.hpp>
#include <yautils/allocators/blockAllocator.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64)
    #include <x86intrin.h>
#endif

#if defined(_WIN32)
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#endif

namespace
{
inline constexpr std::size_t messageBytes    = 256;
inline constexpr std::size_t blockBytes      = 4096;
inline constexpr std::size_t blockAlignment  = 64;
inline constexpr std::size_t blocksPerChunk  = 64;
inline constexpr std::size_t defaultRounds   = 8;
inline constexpr std::size_t defaultMessages = 131'072;
inline constexpr std::size_t defaultWarmup   = 32'768;
inline constexpr std::size_t sampleGroupSize = 64;

using BlockAllocatorType = yautils::allocators::BlockAllocator<blockBytes, blockAlignment, blocksPerChunk>;
using ArenaPtr           = yautils::intrusive::Ptr<yautils::allocators::Arena>;

static_assert(sizeof(void*) == 8, "The benchmark expects a 64-bit platform");
static_assert(defaultMessages % sampleGroupSize == 0, "Message count must be divisible by the sample group size");
static_assert(defaultWarmup % sampleGroupSize == 0, "Warmup count must be divisible by the sample group size");

volatile std::uint64_t checksumSink = 0;

struct Message final
{
    std::uint64_t                 sequence = 0;
    std::uint64_t                 checksum = 0;
    std::array<std::uint64_t, 30> payload;

    explicit Message(std::uint64_t sequenceValue) noexcept
        : sequence(sequenceValue)
        , checksum(sequenceValue ^ 0x9e3779b97f4a7c15ULL)
    {
        payload.front() = sequenceValue;
        payload.back()  = checksum;
    }

    [[nodiscard]] std::uint64_t process(std::uint64_t step) noexcept
    {
        payload[step & 15U]  = checksum ^ step;
        checksum            ^= payload.front() + payload.back() + sequence;
        return checksum;
    }
};

static_assert(sizeof(Message) == messageBytes, "Message must stay 256 bytes");
static_assert(alignof(Message) == alignof(std::uint64_t), "Message alignment changed");

class CountingSource final
{
public:
    explicit CountingSource(BlockAllocatorType& source) noexcept : allocator(source) {}

    [[nodiscard]] std::size_t blockSize() noexcept { return allocator.blockSize(); }
    [[nodiscard]] std::size_t blockAlignment() noexcept { return allocator.blockAlignment(); }

    [[nodiscard]] void* allocateBlock() noexcept
    {
        ++allocateCalls;
        return allocator.allocateBlock();
    }

    void releaseBlock(void* block) noexcept
    {
        ++releaseCalls;
        allocator.releaseBlock(block);
    }

    std::uint64_t allocateCalls = 0;
    std::uint64_t releaseCalls  = 0;

private:
    BlockAllocatorType& allocator;
};

[[nodiscard]] inline std::uint64_t readTsc() noexcept
{
#if defined(__x86_64__) || defined(_M_X64)
    unsigned int auxiliary = 0;
    std::atomic_signal_fence(std::memory_order_seq_cst);
    const std::uint64_t value = __rdtscp(&auxiliary);
    std::atomic_signal_fence(std::memory_order_seq_cst);
    return value;
#else
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch())
            .count());
#endif
}

[[nodiscard]] int pinCurrentThread() noexcept
{
#if defined(_WIN32)
    const DWORD processor = GetCurrentProcessorNumber();
    if (processor < static_cast<DWORD>(sizeof(DWORD_PTR) * 8))
    {
        const DWORD_PTR mask = DWORD_PTR {1} << processor;
        if (SetThreadAffinityMask(GetCurrentThread(), mask) != 0)
        {
            return static_cast<int>(processor);
        }
    }
#endif
    return -1;
}

[[nodiscard]] double measureTscFrequency() noexcept
{
    using Clock          = std::chrono::steady_clock;
    const auto startTime = Clock::now();
    const auto startTsc  = readTsc();
    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    const auto   endTsc  = readTsc();
    const auto   endTime = Clock::now();
    const double seconds = std::chrono::duration<double>(endTime - startTime).count();
    return static_cast<double>(endTsc - startTsc) / seconds;
}

inline void escapePointer(const void* pointer) noexcept
{
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" : : "r"(pointer) : "memory");
#else
    const volatile void* sink = pointer;
    static_cast<void>(sink);
#endif
}

// Each sample covers sampleGroupSize messages so that one pair of rdtscp calls is amortized.
template <typename OperationT>
void measureBatches(std::size_t                 count,
                    OperationT&&                operation,
                    std::vector<std::uint64_t>& samples,
                    std::uint64_t&              checksum) noexcept
{
    const std::size_t sampleCount = count / sampleGroupSize;
    samples.reserve(samples.size() + sampleCount);
    std::size_t messageIndex = 0;
    for (std::size_t sample = 0; sample < sampleCount; ++sample)
    {
        const std::uint64_t start = readTsc();
        for (std::size_t inner = 0; inner < sampleGroupSize; ++inner, ++messageIndex)
        {
            checksum ^= static_cast<std::uint64_t>(operation(messageIndex));
        }
        const std::uint64_t end = readTsc();
        samples.push_back(end - start);
    }
}

[[nodiscard]] ArenaPtr makeArena(CountingSource& source) noexcept
{
    return yautils::allocators::makeArena(source);
}

}  // namespace

int main(int argc, char** argv)
{
    const int   threadAffinityCpu = pinCurrentThread();
    const char* outputPath        = argc > 1 ? argv[1] : "messageAllocationBenchmarkSamples.csv";
    if (argc > 2)
    {
        std::fprintf(stderr, "usage: %s [samples.csv]\n", argv[0]);
        return 2;
    }

    BlockAllocatorType allocator;
    CountingSource     source(allocator);
    ArenaPtr           arena = makeArena(source);
    if (not arena)
    {
        std::fprintf(stderr, "arena creation failed\n");
        return 1;
    }

    std::vector<std::uint64_t> arenaSamples[defaultRounds];
    std::vector<std::uint64_t> newDeleteSamples[defaultRounds];
    std::uint64_t              checksum = 0;

    const auto runArena = [&arena, &checksum](std::size_t count, std::vector<std::uint64_t>& samples) noexcept
    {
        measureBatches(
            count,
            [&arena](std::size_t index) noexcept -> std::uint64_t
            {
                Message* message = arena->create<Message>(index);
                if (message == nullptr)
                {
                    std::abort();
                }
                const std::uint64_t value = message->process(index);
                escapePointer(message);
                message->~Message();
                arena->reset();
                return value;
            },
            samples,
            checksum);
    };

    const auto runNewDelete = [&checksum](std::size_t count, std::vector<std::uint64_t>& samples) noexcept
    {
        measureBatches(
            count,
            [](std::size_t index) noexcept -> std::uint64_t
            {
                Message*            message = new Message(index);
                const std::uint64_t value   = message->process(index);
                escapePointer(message);
                delete message;
                return value;
            },
            samples,
            checksum);
    };

    std::vector<std::uint64_t> timerOverheadSamples;
    std::uint64_t              timerOverheadChecksum = 0;
    measureBatches(
        1'024 * sampleGroupSize,
        [](std::size_t index) noexcept -> std::uint64_t { return index; },
        timerOverheadSamples,
        timerOverheadChecksum);

    std::vector<std::uint64_t> warmupSamples;
    runArena(defaultWarmup, warmupSamples);
    warmupSamples.clear();
    runNewDelete(defaultWarmup, warmupSamples);
    warmupSamples.clear();
    const std::uint64_t allocateCallsBeforeMeasurement = source.allocateCalls;
    const std::uint64_t releaseCallsBeforeMeasurement  = source.releaseCalls;

    for (std::size_t round = 0; round < defaultRounds; ++round)
    {
        if (round % 2 == 0)
        {
            runNewDelete(defaultMessages, newDeleteSamples[round]);
            runArena(defaultMessages, arenaSamples[round]);
        }
        else
        {
            runArena(defaultMessages, arenaSamples[round]);
            runNewDelete(defaultMessages, newDeleteSamples[round]);
        }
    }

    checksumSink                                      = checksum;
    const std::uint64_t allocateCallsAfterMeasurement = source.allocateCalls;
    const std::uint64_t releaseCallsAfterMeasurement  = source.releaseCalls;
    const double        tscHz                         = measureTscFrequency();

    std::FILE* output = std::fopen(outputPath, "wb");
    if (output == nullptr)
    {
        std::perror(outputPath);
        return 1;
    }

    std::fprintf(output, "# tsc_hz=%.0f\n", tscHz);
    std::fprintf(output, "# message_bytes=%zu\n", messageBytes);
    std::fprintf(output, "# block_bytes=%zu\n", blockBytes);
    std::fprintf(output, "# block_alignment=%zu\n", blockAlignment);
    std::fprintf(output, "# blocks_per_chunk=%zu\n", blocksPerChunk);
    std::fprintf(output, "# warmup_messages=%zu\n", defaultWarmup);
    std::fprintf(output, "# sample_group_size=%zu\n", sampleGroupSize);
    std::fprintf(output, "# timer_overhead_samples=%zu\n", timerOverheadSamples.size());
    std::fprintf(output, "# thread_affinity_cpu=%d\n", threadAffinityCpu);
    std::fprintf(output, "# rounds=%zu\n", defaultRounds);
    std::fprintf(output, "# messages_per_round=%zu\n", defaultMessages);
    std::fprintf(output,
                 "# arena_source_allocate_calls_before=%llu\n",
                 static_cast<unsigned long long>(allocateCallsBeforeMeasurement));
    std::fprintf(output,
                 "# arena_source_allocate_calls_after=%llu\n",
                 static_cast<unsigned long long>(allocateCallsAfterMeasurement));
    std::fprintf(output,
                 "# arena_source_release_calls_before=%llu\n",
                 static_cast<unsigned long long>(releaseCallsBeforeMeasurement));
    std::fprintf(output,
                 "# arena_source_release_calls_after=%llu\n",
                 static_cast<unsigned long long>(releaseCallsAfterMeasurement));
    std::fprintf(output, "strategy,round,cycles\n");
    for (const std::uint64_t cycles : timerOverheadSamples)
    {
        std::fprintf(output, "timerOverhead,0,%llu\n", static_cast<unsigned long long>(cycles));
    }
    for (std::size_t round = 0; round < defaultRounds; ++round)
    {
        for (const std::uint64_t cycles : arenaSamples[round])
        {
            std::fprintf(output, "arena,%zu,%llu\n", round, static_cast<unsigned long long>(cycles));
        }
        for (const std::uint64_t cycles : newDeleteSamples[round])
        {
            std::fprintf(output, "newDelete,%zu,%llu\n", round, static_cast<unsigned long long>(cycles));
        }
    }
    std::fclose(output);

    if (allocateCallsBeforeMeasurement != allocateCallsAfterMeasurement or
        releaseCallsBeforeMeasurement != releaseCallsAfterMeasurement)
    {
        std::fprintf(stderr, "unexpected block-source calls during measurement\n");
        return 1;
    }

    std::printf("wrote %s: %zu arena and %zu new/delete batches of %zu cycles per round, tsc_hz=%.0f\n",
                outputPath,
                arenaSamples[0].size(),
                newDeleteSamples[0].size(),
                sampleGroupSize,
                tscHz);
    std::printf("arena block-source calls during measurement: allocate=%llu release=%llu\n",
                static_cast<unsigned long long>(allocateCallsAfterMeasurement - allocateCallsBeforeMeasurement),
                static_cast<unsigned long long>(releaseCallsAfterMeasurement - releaseCallsBeforeMeasurement));
    return 0;
}
