#pragma once
#include <cstddef>

namespace frozen_py {

struct PyModule {
    const char* name;
    const char* source;
};

constexpr size_t MODULE_COUNT = 0;
constexpr PyModule MODULES[] = {
};

} // namespace frozen_py
