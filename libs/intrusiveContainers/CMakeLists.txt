cpp_utils_library(intrusiveContainers)

if(BUILD_TESTING)
    cpp_utils_add_test(intrusiveContainers tests/intrusiveContainersTests.cpp)
endif()

cpp_utils_install(intrusiveContainers)
