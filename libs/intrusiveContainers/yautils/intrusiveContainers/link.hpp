#ifndef YautilsIntrusiveContainersLinkHpp
#define YautilsIntrusiveContainersLinkHpp

namespace yautils::intrusive
{
template <typename ValueT>
class Link;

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
