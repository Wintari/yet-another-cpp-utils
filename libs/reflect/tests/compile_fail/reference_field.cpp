#include "yautils/reflect.hpp"

struct Body
{
    int& reference;
    int  value;
};

static_assert(yautils::reflect::fieldsCount<Body>() == 2);
