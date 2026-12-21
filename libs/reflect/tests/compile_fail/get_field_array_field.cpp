#include "yautils/reflect.hpp"

struct Body
{
    int data[1];
    int value;
};

int main()
{
    Body  body {};
    auto& field = yautils::reflect::getField<0>(body);
    static_cast<void>(field);
}
