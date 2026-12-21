#include "yautils/reflect.hpp"

struct Base
{
    int baseValue;
};
struct Body : Base
{
    int value;
};

static_assert(yautils::reflect::fieldsCount<Body>() == 2);
