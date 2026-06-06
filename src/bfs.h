// bfs.h - Breadth-First Search shortest path (used by chaser ghost).
#pragma once

#include <vector>
#include "maze.h"

namespace tbye {

struct PathResult {
    std::vector<int> path;          // sequence of cell indices from src to dst
    std::vector<int> visitedOrder;  // order in which nodes were popped (for visualization)
    int length = 0;                 // number of edges
    bool found = false;
};

// Returns shortest path from src to dst on the walkable graph.
PathResult bfsShortestPath(const Maze& maze, int src, int dst, bool ghost = true);

// Returns the next index ghost should move to in order to reach target via BFS.
// If unreachable, returns src.
int bfsNextStep(const Maze& maze, int src, int dst);

} // namespace tbye
