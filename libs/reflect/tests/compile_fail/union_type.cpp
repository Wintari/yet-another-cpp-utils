#include "yautils/reflect.hpp"

union Body { int number; double other; };

static_assert(yautils::reflect::fieldCount<Body>() == 2);
