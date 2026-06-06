// greedy.cpp
#include "greedy.h"

#include <cstdlib>
#include <climits>

namespace tbye {

int manhattan(const Maze& maze, int a, int b) {
    int ar = maze.row(a), ac = maze.col(a);
    int br = maze.row(b), bc = maze.col(b);
    int dr = std::abs(ar - br);
    int dc = std::abs(ac - bc);
    // wrap horizontally
    int wrapDc = maze.cols() - dc;
    if (wrapDc < dc) dc = wrapDc;
    return dr + dc;
}

int greedyNextStep(const Maze& maze, int src, int dst, int prev) {
    const auto& adj = maze.ghostNeighbors(src);
    if (adj.empty()) return src;
    int best = src;
    int bestDist = INT_MAX;
    for (int v : adj) {
        if (v == prev && adj.size() > 1) continue; // avoid reversing if possible
        int d = manhattan(maze, v, dst);
        if (d < bestDist) {
            bestDist = d;
            best = v;
        }
    }
    if (best == src) {
        // forced reverse
        return adj[0];
    }
    return best;
}

} // namespace tbye
