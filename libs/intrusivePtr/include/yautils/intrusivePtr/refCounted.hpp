#ifndef YautilsIntrusivePtrRefCountedHpp
#define YautilsIntrusivePtrRefCountedHpp

#include <atomic>
#include <cstddef>
#include <type_traits>

namespace yautils::intrusive
{
template <typename DerivedT>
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
            delete static_cast<const DerivedT*>(this);
        }
    }

private:
    friend DerivedT;

    RefCounted() noexcept  = default;
    ~RefCounted() noexcept = default;

    mutable std::atomic<std::size_t> refCount {0};
};
}  // namespace yautils::intrusive

#endif
