#include "language/plugins/options.h"

using namespace std;

namespace language::plugins {

bool Options::contains(const string& key) const
{
    return storage.contains(key);
}

} // namespace language::plugins
