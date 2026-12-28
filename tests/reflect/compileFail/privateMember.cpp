#include <yautils/reflect.hpp>

struct Body
{
    int visible;

private:
    int hidden;
};

static_assert(yautils::fieldsCount<Body>() == 1);
