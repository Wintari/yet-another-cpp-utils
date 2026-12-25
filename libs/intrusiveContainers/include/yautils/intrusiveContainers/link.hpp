#ifndef YautilsIntrusiveContainersLinkHpp
#define YautilsIntrusiveContainersLinkHpp

#include <concepts>

namespace yautils::intrusive
{
template <typename ValueT>
class Link;

namespace details
{
template <typename ValueT>
constexpr void validateNodeType() noexcept
{
    static_assert(std::derived_from<ValueT, Link<ValueT>>,
                  "intrusive container nodes must publicly derive from Link<ValueT>");
}
}  // namespace details

template <typename ValueT>
class Link
{
public:
    Link(const Link&)            = delete;
    Link& operator=(const Link&) = delete;
    Link(Link&&)                 = delete;
    Link& operator=(Link&&)      = delete;

protected:
    ~Link() noexcept = default;

private:
    friend ValueT;

    template <typename>
    friend class List;

    Link() noexcept = default;

    ValueT* nextValue = nullptr;
};

}  // namespace yautils::intrusive

#endif
