#include "yautils/reflect.hpp"

struct Body
{
    unsigned first  : 3;
    unsigned second : 5;
};

static_assert(yautils::reflect::fieldsCount<Body>() == 2);
