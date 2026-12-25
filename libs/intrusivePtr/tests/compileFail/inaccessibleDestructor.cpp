#include <yautils/intrusivePtr/ptr.hpp>

struct HiddenDestructor
{
    void addRef() const noexcept {}
    void release() const noexcept {}

private:
    ~HiddenDestructor() = default;
};

void useHidden(HiddenDestructor* value)
{
    yautils::intrusive::Ptr<HiddenDestructor> pointer(value);
}

int main()
{
    return 0;
}
