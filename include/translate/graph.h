#ifndef TRANSLATE_GRAPH_H
#define TRANSLATE_GRAPH_H

#include <string>
#include <utility>
#include <vector>

namespace translate {

/*
  The transitive closure of the relation given by the pairs, sorted, as
  transitive_closure in graph.py.
*/
std::vector<std::pair<std::string, std::string>> transitive_closure(
    const std::vector<std::pair<std::string, std::string>>& pairs);

} // namespace translate

#endif
