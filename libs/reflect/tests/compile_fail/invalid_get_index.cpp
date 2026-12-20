#include "yautils/reflect.hpp"

struct Body { int first; int second; };

int main() { Body body {}; return yautils::reflect::get<2>(body); }
