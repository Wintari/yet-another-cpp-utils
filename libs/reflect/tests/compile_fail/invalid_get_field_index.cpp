#include "yautils/reflect.hpp"

struct Body
{
    int first;
    int second;
};

int main()
{
    Body body {};
    static_cast<void>(yautils::reflect::getField<2>(body));
}
