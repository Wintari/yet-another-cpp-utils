#include "yautils/reflect.hpp"

struct Body
{
    int data[1];
    int value;
};

using Bad = yautils::reflect::FieldsTuple<Body>;
