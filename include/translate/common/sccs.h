#ifndef TRANSLATE_COMMON_SCCS_H
#define TRANSLATE_COMMON_SCCS_H

#include <vector>

namespace translate::common {

/*
  The strongly connected components of the graph whose nodes 0, ..., N-1
  have the given successors, in a topological order of the graph of the
  components.
*/
std::vector<std::vector<int>>
get_sccs_adjacency_list(const std::vector<std::vector<int>>& adjacency_list);

} // namespace translate::common

#endif
