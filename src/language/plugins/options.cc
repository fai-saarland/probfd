#include "language/plugins/options.h"

using namespace std;

namespace language::plugins {

Options::Options(const vector<ArgumentInfo>& arguments, vector<any> values)
    : arguments(arguments)
    , values(std::move(values))
{
    if (this->values.size() != arguments.size()) {
        throw invalid_argument(format(
            "Expected {} argument values, but got {}.",
            arguments.size(),
            this->values.size()));
    }
}

size_t Options::size() const
{
    return values.size();
}

bool Options::contains(size_t index) const
{
    return values.at(index).has_value();
}

} // namespace language::plugins
