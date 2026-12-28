#include <yautils/reflect.hpp>

struct Base
{
    int baseValue;
};
struct Body : Base
{
    int value;
};

static_assert(yautils::fieldsCount<Body>() == 2);
