#include "translate/common/sccs.h"

#include <algorithm>
#include <cstddef>

namespace translate::common {

std::vector<std::vector<int>>
get_sccs_adjacency_list(const std::vector<std::vector<int>>& adjacency_list)
{
    // Tarjan's algorithm with an explicit stack instead of recursion.
    const std::size_t num_nodes = adjacency_list.size();
    std::vector<int> indices(num_nodes, 0);
    std::vector<int> lowlinks(num_nodes, -1);
    std::vector<int> stack_indices(num_nodes, -1);
    std::vector<int> stack;
    std::vector<std::vector<int>> sccs;
    int current_index = 0;

    struct Frame {
        int vertex;
        std::size_t succ_index;
    };

    for (std::size_t start = 0; start != num_nodes; ++start) {
        if (indices[start] != 0) {
            continue;
        }
        const auto begin = [&](int v) {
            const auto vertex = static_cast<std::size_t>(v);
            indices[vertex] = ++current_index;
            lowlinks[vertex] = current_index;
            stack_indices[vertex] = static_cast<int>(stack.size());
            stack.push_back(v);
        };
        std::vector<Frame> iter_stack;
        begin(static_cast<int>(start));
        iter_stack.push_back(
            {.vertex = static_cast<int>(start), .succ_index = 0});
        while (!iter_stack.empty()) {
            Frame& frame = iter_stack.back();
            const auto v = static_cast<std::size_t>(frame.vertex);
            const std::vector<int>& successors = adjacency_list[v];
            if (frame.succ_index == successors.size()) {
                if (lowlinks[v] == indices[v]) {
                    const auto stack_index =
                        static_cast<std::size_t>(stack_indices[v]);
                    std::vector<int> scc(
                        stack.begin() +
                            static_cast<std::ptrdiff_t>(stack_index),
                        stack.end());
                    stack.resize(stack_index);
                    for (const int n : scc) {
                        stack_indices[static_cast<std::size_t>(n)] = -1;
                    }
                    sccs.push_back(std::move(scc));
                }
                iter_stack.pop_back();
                if (!iter_stack.empty()) {
                    // Return to the caller.
                    Frame& caller = iter_stack.back();
                    const auto u = static_cast<std::size_t>(caller.vertex);
                    lowlinks[u] = std::min(lowlinks[u], lowlinks[v]);
                    ++caller.succ_index;
                }
                continue;
            }
            const int w = successors[frame.succ_index];
            const auto successor = static_cast<std::size_t>(w);
            if (indices[successor] == 0) {
                begin(w);
                iter_stack.push_back({.vertex = w, .succ_index = 0});
            } else {
                if (stack_indices[successor] != -1) {
                    lowlinks[v] = std::min(lowlinks[v], indices[successor]);
                }
                ++frame.succ_index;
            }
        }
    }
    std::ranges::reverse(sccs);
    return sccs;
}

} // namespace translate::common
