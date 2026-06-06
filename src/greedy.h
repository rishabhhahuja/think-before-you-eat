// greedy.h - Locally optimal ghost decision making.
#pragma once

#include "maze.h"

namespace tbye {

// Picks the neighbor that minimizes Manhattan distance to the player.
// This is the "greedy" choice and may get stuck in walls / corners.
int greedyNextStep(const Maze& maze, int src, int dst, int prev);

// Manhattan distance helper.
int manhattan(const Maze& maze, int a, int b);

} // namespace tbye
