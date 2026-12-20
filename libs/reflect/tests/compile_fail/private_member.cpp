#include "yautils/reflect.hpp"

struct Body { int visible;
private:
    int hidden;
};

static_assert(yautils::reflect::fieldCount<Body>() == 1);
