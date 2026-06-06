// dfs.cpp
#include "dfs.h"

#include <stack>
#include <vector>
#include <algorithm>

namespace tbye {

std::vector<int> dfsExploration(const Maze& maze, int src, int maxNodes) {
    std::vector<int> visited;
    std::vector<char> seen(maze.size(), 0);
    std::stack<int> st;
    st.push(src);
    seen[src] = 1;
    while (!st.empty() && static_cast<int>(visited.size()) < maxNodes) {
        int u = st.top(); st.pop();
        visited.push_back(u);
        const auto& adj = maze.ghostNeighbors(u);
        // push in reverse so first neighbor comes out first
        for (auto it = adj.rbegin(); it != adj.rend(); ++it) {
            int v = *it;
            if (!seen[v]) {
                seen[v] = 1;
                st.push(v);
            }
        }
    }
    return visited;
}

int dfsRandomNextStep(const Maze& maze, int cur, int prev, std::mt19937& rng) {
    const auto& adj = maze.ghostNeighbors(cur);
    if (adj.empty()) return cur;

    // Prefer not to reverse direction
    std::vector<int> options;
    options.reserve(adj.size());
    for (int v : adj) if (v != prev) options.push_back(v);
    if (options.empty()) options = adj;

    std::uniform_int_distribution<int> dist(0, static_cast<int>(options.size()) - 1);
    return options[dist(rng)];
}

} // namespace tbye
