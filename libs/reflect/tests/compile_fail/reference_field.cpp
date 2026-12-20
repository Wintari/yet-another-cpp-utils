#include "yautils/reflect.hpp"

struct Body { int& reference; int value; };

static_assert(yautils::reflect::fieldCount<Body>() == 2);
