if (NOT BUILD_TESTS)
    return()
endif ()

include(FetchContent)
include(GoogleTest)

set(FETCHCONTENT_QUIET FALSE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG f8d7d77c06936315286eb55f8de22cd23c188571 # release-1.14.0
    SYSTEM
    FIND_PACKAGE_ARGS NAMES GTest
)

FetchContent_MakeAvailable(googletest)

# Group the GoogleTest targets in IDE folders. If GoogleTest was fetched, the
# GTest:: targets are aliases, and the properties have to be set on the
# targets they refer to.
foreach (lib gtest gtest_main gmock gmock_main)
    get_target_property(lib_target GTest::${lib} ALIASED_TARGET)
    if (NOT lib_target)
        set(lib_target GTest::${lib})
    endif ()

    if (lib MATCHES "^gtest")
        set_target_properties(${lib_target} PROPERTIES FOLDER "GTest")
    else ()
        set_target_properties(${lib_target} PROPERTIES FOLDER "GMock")
    endif ()
endforeach ()

add_executable(probfd_tests test_main.cc)
target_link_libraries(probfd_tests PRIVATE GTest::gtest)

include(TestFiles)

# The tests locate the files in resources/ via this directory, so they do not
# depend on their working directory.
target_compile_definitions(
    test_utils_obj
    PRIVATE PROBFD_TEST_RESOURCES_DIR="${PROJECT_SOURCE_DIR}/resources"
)

gtest_discover_tests(
    probfd_tests
    DISCOVERY_MODE PRE_TEST
)
