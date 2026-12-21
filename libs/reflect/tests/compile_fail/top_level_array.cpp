#include "yautils/reflect.hpp"

using Body = int[3];

static_assert(yautils::reflect::fieldCount<Body>() == 3);
