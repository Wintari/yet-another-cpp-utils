#include "yautils/reflect.hpp"

struct Body
{
    char name[4];
    int  value;
};

static_assert(yautils::reflect::fieldsCount<Body>() == 2);
