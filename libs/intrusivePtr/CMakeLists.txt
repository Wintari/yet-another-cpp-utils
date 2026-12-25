cpp_utils_library(intrusivePtr)

if(BUILD_TESTING)
    find_package(Threads REQUIRED)

    cpp_utils_add_test(intrusivePtr tests/intrusivePtrTests.cpp)
    target_link_libraries(cpp_utils_intrusivePtr_tests PRIVATE Threads::Threads)
    add_test(NAME cpp_utils_intrusivePtr_terminateDeref COMMAND cpp_utils_intrusivePtr_tests --expect-terminate-deref)
    add_test(NAME cpp_utils_intrusivePtr_terminateArrow COMMAND cpp_utils_intrusivePtr_tests --expect-terminate-arrow)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        file(GLOB intrusivePtrCompileFailSources CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/compileFail/*.cpp")
        foreach(intrusivePtrCompileFailSource IN LISTS intrusivePtrCompileFailSources)
            get_filename_component(intrusivePtrCompileFailName "${intrusivePtrCompileFailSource}" NAME_WE)
            if(intrusivePtrCompileFailName STREQUAL "nonFinalRefCounted")
                set(intrusivePtrCompileFailExpected "RefCounted<DerivedT> requires DerivedT to be final or have a virtual destructor")
            elseif(intrusivePtrCompileFailName STREQUAL "throwingDeleter")
                set(intrusivePtrCompileFailExpected "RefCounted deleter must be noexcept-invocable with DerivedT*")
            elseif(intrusivePtrCompileFailName MATCHES "^(inaccessibleDestructor|throwingDestructor)$")
                set(intrusivePtrCompileFailExpected "Ptr requires public noexcept addRef/release and a public noexcept destructor")
            else()
                message(FATAL_ERROR "cpp_utils: no expected diagnostic for intrusivePtr compile-fail source ${intrusivePtrCompileFailSource}")
            endif()
            add_test(
                NAME "cpp_utils_intrusivePtr_compileFail_${intrusivePtrCompileFailName}"
                COMMAND "${CMAKE_COMMAND}"
                        "-DCOMPILER=${CMAKE_CXX_COMPILER}"
                        "-DINCLUDE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/include"
                        "-DEXPECT=${intrusivePtrCompileFailExpected}"
                        "-DSOURCE=${intrusivePtrCompileFailSource}"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runCompileFail.cmake"
            )
        endforeach()
    endif()
endif()

cpp_utils_install(intrusivePtr)
