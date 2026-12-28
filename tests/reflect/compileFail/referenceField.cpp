#include <yautils/reflect.hpp>

struct Body
{
    int& reference;
    int  value;
};

static_assert(yautils::fieldsCount<Body>() == 2);
