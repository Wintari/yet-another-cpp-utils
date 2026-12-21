#include "yautils/reflect.hpp"

struct Body
{
    int data[1];
    int value;
};

int main()
{
    Body body {};
    auto view = yautils::reflect::fields(body);
    static_cast<void>(view);
}
