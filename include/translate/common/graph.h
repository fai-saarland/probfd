#ifndef TRANSLATE_COMMON_GRAPH_H
#define TRANSLATE_COMMON_GRAPH_H

#include <string>
#include <utility>
#include <vector>

namespace translate::common {

/*
  The transitive closure of the relation given by the pairs, sorted.
*/
std::vector<std::pair<std::string, std::string>> transitive_closure(
    const std::vector<std::pair<std::string, std::string>>& pairs);

} // namespace translate::common

#endif
