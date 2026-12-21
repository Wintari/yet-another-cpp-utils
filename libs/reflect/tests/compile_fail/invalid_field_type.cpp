#include "yautils/reflect.hpp"

struct Body
{
    int first;
    int second;
};

using Bad = yautils::reflect::FieldType<2, Body>;
