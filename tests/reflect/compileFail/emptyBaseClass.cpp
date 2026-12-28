#include <yautils/reflect.hpp>

struct Base
{
};
struct Body : Base
{
    int value;
};

static_assert(yautils::fieldsCount<Body>() == 1);
