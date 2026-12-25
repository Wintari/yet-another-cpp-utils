#include "yautils/intrusivePtr/ptr.hpp"
#include "yautils/intrusivePtr/refCounted.hpp"

struct Value;

struct ThrowingDeleter
{
    void operator()(Value* value) const noexcept(false);
};

struct Value final : yautils::intrusive::RefCounted<Value, ThrowingDeleter>
{
};

int main()
{
    yautils::intrusive::Ptr<Value> value(new Value);
    value.reset();
    return 0;
}
