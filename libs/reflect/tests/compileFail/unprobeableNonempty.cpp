#include "yautils/reflect.hpp"

struct WeirdField
{
    WeirdField() = default;
    template <class T>
    WeirdField(T&&) = delete;
};

struct Body
{
    WeirdField first;
    int        second;
};

static_assert(yautils::fieldsCount<Body>() == 0);
