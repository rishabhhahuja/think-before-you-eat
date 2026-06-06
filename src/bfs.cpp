// bfs.cpp
#include "bfs.h"

#include <queue>
#include <vector>

namespace tbye {

PathResult bfsShortestPath(const Maze& maze, int src, int dst, bool ghost) {
    PathResult res;
    if (src == dst) {
        res.found = true;
        res.path.push_back(src);
        res.visitedOrder.push_back(src);
        return res;
    }
    int n = maze.size();
    std::vector<int> parent(n, -1);
    std::vector<char> visited(n, 0);
    std::queue<int> q;

    q.push(src);
    visited[src] = 1;
    parent[src] = src;

    while (!q.empty()) {
        int u = q.front(); q.pop();
        res.visitedOrder.push_back(u);
        if (u == dst) {
            res.found = true;
            break;
        }
        const auto& adj = ghost ? maze.ghostNeighbors(u) : maze.neighbors(u);
        for (int v : adj) {
            if (!visited[v]) {
                visited[v] = 1;
                parent[v] = u;
                q.push(v);
            }
        }
    }

    if (res.found) {
        // reconstruct
        std::vector<int> rev;
        int cur = dst;
        while (cur != src) {
            rev.push_back(cur);
            cur = parent[cur];
        }
        rev.push_back(src);
        res.path.assign(rev.rbegin(), rev.rend());
        res.length = static_cast<int>(res.path.size()) - 1;
    }
    return res;
}

int bfsNextStep(const Maze& maze, int src, int dst) {
    auto r = bfsShortestPath(maze, src, dst, true);
    if (!r.found || r.path.size() < 2) return src;
    return r.path[1];
}

} // namespace tbye
