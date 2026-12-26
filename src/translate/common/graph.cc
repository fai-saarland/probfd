#include "translate/common/graph.h"

#include <set>

namespace translate::common {

std::vector<std::pair<std::string, std::string>> transitive_closure(
    const std::vector<std::pair<std::string, std::string>>& pairs)
{
    // Warshall's algorithm.
    std::set<std::pair<std::string, std::string>> result(
        pairs.begin(),
        pairs.end());
    std::set<std::string> nodes;
    for (const auto& [u, v] : pairs) {
        nodes.insert(u);
        nodes.insert(v);
    }
    for (const std::string& k : nodes) {
        for (const std::string& i : nodes) {
            if (!result.contains({i, k})) {
                continue;
            }
            for (const std::string& j : nodes) {
                if (result.contains({k, j})) {
                    result.emplace(i, j);
                }
            }
        }
    }
    return {result.begin(), result.end()};
}

} // namespace translate::common
