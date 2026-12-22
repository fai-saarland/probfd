#include "tests/test_resources.h"

namespace tests {

std::filesystem::path get_test_resource(std::string_view relative_path)
{
    return std::filesystem::path(PROBFD_TEST_RESOURCES_DIR) / relative_path;
}

} // namespace tests
