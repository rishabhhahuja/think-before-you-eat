// dijkstra.cpp
#include "dijkstra.h"

#include <queue>
#include <vector>
#include <limits>
#include <unordered_set>

namespace tbye {

namespace {
struct PQNode {
    int v;
    int dist;
    bool operator<(const PQNode& o) const { return dist > o.dist; } // min-heap
};
} // namespace

PathResult dijkstraShortestPath(const Maze& maze, int src, int dst,
                                const std::vector<int>& dangerCells) {
    PathResult res;
    int n = maze.size();
    const int INF = std::numeric_limits<int>::max() / 4;

    std::unordered_set<int> danger(dangerCells.begin(), dangerCells.end());

    std::vector<int> dist(n, INF);
    std::vector<int> parent(n, -1);
    dist[src] = 0;
    parent[src] = src;

    std::priority_queue<PQNode> pq;
    pq.push({src, 0});

    while (!pq.empty()) {
        PQNode pqn = pq.top(); pq.pop(); int u = pqn.v; int d = pqn.dist;
        if (d > dist[u]) continue;
        res.visitedOrder.push_back(u);
        if (u == dst) break;

        for (int v : maze.ghostNeighbors(u)) {
            int w = 1;
            // High cost to traverse cells with a power pellet (ghost avoids)
            auto t = maze.typeAt(maze.row(v), maze.col(v));
            if (t == CellType::POWER_PELLET) w += 10;
            // Danger-zone weighting (cells provided by the caller)
            if (danger.count(v)) w += 8;

            int nd = d + w;
            if (nd < dist[v]) {
                dist[v] = nd;
                parent[v] = u;
                pq.push({v, nd});
            }
        }
    }

    if (dist[dst] < INF) {
        res.found = true;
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

int dijkstraNextStep(const Maze& maze, int src, int dst,
                     const std::vector<int>& dangerCells) {
    auto r = dijkstraShortestPath(maze, src, dst, dangerCells);
    if (!r.found || r.path.size() < 2) return src;
    return r.path[1];
}

} // namespace tbye
