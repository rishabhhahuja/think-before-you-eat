// dijkstra.h - Weighted shortest path (used by smart ghost).
#pragma once

#include <vector>
#include "maze.h"
#include "bfs.h"   // PathResult

namespace tbye {

// Cost function: weighted edges based on the destination cell type.
// Power pellets discourage the ghost (high cost) -> the ghost tends to avoid
// chasing through them, simulating "intelligent fear of power pellets".
PathResult dijkstraShortestPath(const Maze& maze,
                                int src, int dst,
                                const std::vector<int>& dangerCells = {});

// Returns the next cell index to step toward dst using Dijkstra.
int dijkstraNextStep(const Maze& maze, int src, int dst,
                     const std::vector<int>& dangerCells = {});

} // namespace tbye
