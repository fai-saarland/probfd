option(BUILD_TESTS "Enables the unit tests." OFF)

if (NOT BUILD_TESTS)
    return()
endif ()

enable_testing()

include(FetchContent)
include(GoogleTest)

Set(FETCHCONTENT_QUIET FALSE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG f8d7d77c06936315286eb55f8de22cd23c188571 # release-1.14.0
    FIND_PACKAGE_ARGS NAMES GTest
)

FetchContent_MakeAvailable(googletest)

get_target_property(gtest_target GTest::gtest ALIASED_TARGET)

if (NOT gtest_target)
    set(gtest_target GTest::gtest)
endif ()

get_target_property(gmock_main_target GTest::gmock_main ALIASED_TARGET)

if (NOT gmock_main_target)
    set(gmock_main_target GTest::gmock_main)
endif ()

get_target_property(gmock_target GTest::gmock ALIASED_TARGET)

if (NOT gmock_target)
    set(gmock_target GTest::gmock)
endif ()

get_target_property(gtest_main_target GTest::gtest_main ALIASED_TARGET)

if (NOT gtest_main_target)
    set(gtest_main_target GTest::gtest_main)
endif ()

set_target_properties(${gtest_target} PROPERTIES FOLDER "GTest")
set_target_properties(${gtest_main_target} PROPERTIES FOLDER "GTest")
set_target_properties(${gmock_target} PROPERTIES FOLDER "GMock")
set_target_properties(${gmock_main_target} PROPERTIES FOLDER "GMock")

add_executable(probfd_tests test_main.cc)
target_link_libraries(probfd_tests PRIVATE GTest::gtest)

include(TestFiles)

gtest_discover_tests(
    probfd_tests
    DISCOVERY_MODE PRE_TEST
)