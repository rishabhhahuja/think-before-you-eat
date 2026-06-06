// dfs.h - Depth-First Search exploration (used by random wandering ghost).
#pragma once

#include <vector>
#include <random>
#include "maze.h"
#include "bfs.h" // PathResult

namespace tbye {

// Iterative DFS exploration starting at src; returns the order of visited nodes
// (used for visualizing the ghost's "exploration trail").
std::vector<int> dfsExploration(const Maze& maze, int src, int maxNodes = 50);

// Picks a random walkable neighbor for a wandering ghost. Avoids reversing
// direction when possible (gives a more "natural" wander). The ghost is
// represented by its current cell and its previous cell.
int dfsRandomNextStep(const Maze& maze, int cur, int prev, std::mt19937& rng);

} // namespace tbye
