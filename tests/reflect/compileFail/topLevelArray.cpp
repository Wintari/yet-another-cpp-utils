#include <yautils/reflect.hpp>

using Body = int[3];

static_assert(yautils::fieldsCount<Body>() == 3);
