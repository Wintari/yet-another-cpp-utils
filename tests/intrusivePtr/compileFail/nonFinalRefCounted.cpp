#include <yautils/intrusivePtr/refCounted.hpp>

struct NonFinal : yautils::intrusive::RefCounted<NonFinal>
{
};

int main()
{
    NonFinal value;
    value.release();
    return 0;
}
