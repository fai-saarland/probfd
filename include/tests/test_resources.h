#ifndef TESTS_TEST_RESOURCES_H
#define TESTS_TEST_RESOURCES_H

#include <filesystem>
#include <string_view>

namespace tests {

/// Returns the path of a file in the resources directory of the project,
/// given relative to that directory. The path does not depend on the working
/// directory of the tests.
std::filesystem::path get_test_resource(std::string_view relative_path);

} // namespace tests

#endif
