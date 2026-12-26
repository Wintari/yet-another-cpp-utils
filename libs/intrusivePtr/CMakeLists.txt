cpp_utils_library(intrusivePtr)

if(BUILD_TESTING)
    find_package(Threads REQUIRED)

    cpp_utils_add_test(intrusivePtr tests/intrusivePtrTests.cpp)
    target_link_libraries(cpp_utils_intrusivePtr_tests PRIVATE Threads::Threads)
    add_test(NAME cpp_utils_intrusivePtr_terminateDeref COMMAND cpp_utils_intrusivePtr_tests --expect-terminate-deref)
    add_test(NAME cpp_utils_intrusivePtr_terminateArrow COMMAND cpp_utils_intrusivePtr_tests --expect-terminate-arrow)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        cpp_utils_add_compile_fail_tests(intrusivePtr
            INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
            EXPECTED
                nonFinalRefCounted "RefCounted<DerivedT> requires DerivedT to be final or have a virtual destructor"
                throwingDeleter "RefCounted deleter must be noexcept-invocable with DerivedT*"
                inaccessibleDestructor "Ptr requires public noexcept addRef/release and a public noexcept destructor"
                throwingDestructor "Ptr requires public noexcept addRef/release and a public noexcept destructor"
        )
    endif()
endif()

cpp_utils_install(intrusivePtr)
