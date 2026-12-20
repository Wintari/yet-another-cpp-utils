#include "yautils/reflect.hpp"

struct Base { int baseValue; };
struct Body : Base { int value; };

static_assert(yautils::reflect::fieldCount<Body>() == 2);
