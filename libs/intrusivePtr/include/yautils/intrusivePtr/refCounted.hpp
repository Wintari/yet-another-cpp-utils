#ifndef YautilsIntrusivePtrRefCountedHpp
#define YautilsIntrusivePtrRefCountedHpp

#include <atomic>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace yautils::intrusive
{
template <typename DerivedT, typename DeleterT = std::default_delete<DerivedT>>
class RefCounted
{
public:
    RefCounted(const RefCounted&)            = delete;
    RefCounted& operator=(const RefCounted&) = delete;
    RefCounted(RefCounted&&)                 = delete;
    RefCounted& operator=(RefCounted&&)      = delete;

    void addRef() const noexcept { refCount.fetch_add(1, std::memory_order_relaxed); }

    void release() const noexcept
    {
        static_assert(std::is_final_v<DerivedT> or std::has_virtual_destructor_v<DerivedT>,
                      "RefCounted<DerivedT> requires DerivedT to be final or have a virtual destructor");
        if (refCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            if constexpr (std::is_same_v<DeleterT, std::default_delete<DerivedT>>)
            {
                delete static_cast<const DerivedT*>(this);
            }
            else
            {
                static_assert(std::is_nothrow_invocable_v<DeleterT&, DerivedT*>,
                              "RefCounted deleter must be noexcept-invocable with DerivedT*");
                static_assert(std::is_nothrow_move_constructible_v<DeleterT>,
                              "RefCounted deleter must be nothrow-move-constructible");
                // Detach before invoking: delete may destroy this object and its deleter member.
                DeleterT localDeleter(std::move(deleter));
                // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): release() is const, deleters take DerivedT*
                localDeleter(const_cast<DerivedT*>(static_cast<const DerivedT*>(this)));
            }
        }
    }

private:
    friend DerivedT;

    RefCounted() noexcept = default;
    explicit RefCounted(DeleterT deleterValue) noexcept : deleter(std::move(deleterValue)) {}
    ~RefCounted() noexcept = default;

    mutable std::atomic<std::size_t>       refCount {0};
    [[no_unique_address]] mutable DeleterT deleter {};
};
}  // namespace yautils::intrusive

#endif
