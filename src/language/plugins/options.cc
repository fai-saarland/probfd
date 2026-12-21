#include "language/plugins/options.h"

#include <algorithm>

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

bool Options::contains(const string& key) const
{
    const optional<size_t> index = find_index(key);
    return index && contains(*index);
}

optional<size_t> Options::find_index(const string& key) const
{
    const auto it = ranges::find(arguments, key, &ArgumentInfo::key);
    if (it == arguments.end()) return nullopt;
    return it - arguments.begin();
}

} // namespace language::plugins
