#include "yautils/reflect.hpp"

struct Body
{
    int first;
    int second;
};

int main()
{
    Body body {};
    static_cast<void>(yautils::getField<2>(body));
}
