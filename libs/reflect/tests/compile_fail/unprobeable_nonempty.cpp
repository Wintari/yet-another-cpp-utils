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

static_assert(yautils::reflect::fieldsCount<Body>() == 0);
