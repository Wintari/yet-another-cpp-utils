#include "yautils/reflect.hpp"

union Body
{
    int    number;
    double other;
};

static_assert(yautils::reflect::fieldsCount<Body>() == 2);
