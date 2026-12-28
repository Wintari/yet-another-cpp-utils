#include <yautils/reflect.hpp>

struct Body
{
    int data[1];
    int value;
};

static_assert(yautils::fieldsCount<Body>() == 2);
