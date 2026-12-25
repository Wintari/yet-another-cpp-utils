#include "yautils/intrusivePtr/ptr.hpp"

struct ThrowingDestructor
{
    void addRef() const noexcept {}
    void release() const noexcept {}
    ~ThrowingDestructor() noexcept(false) {}
};

void useThrowing(ThrowingDestructor* value)
{
    yautils::intrusive::Ptr<ThrowingDestructor> pointer(value);
}

int main()
{
    return 0;
}
