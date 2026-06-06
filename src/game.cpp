// game.cpp
#include "game.h"

#include "bfs.h"
#include "dfs.h"
#include "dijkstra.h"
#include "greedy.h"

#include <chrono>
#include <algorithm>

namespace tbye {

Game::Game() : rng_(static_cast<uint32_t>(
    std::chrono::steady_clock::now().time_since_epoch().count())) {
    reset();
}

void Game::reset() {
    maze_ = Maze();
    state_ = GameState{};
    state_.totalPellets = maze_.totalPellets();
    state_.player = maze_.playerStart();
    state_.currentDir = Direction::NONE;
    state_.desiredDir = Direction::NONE;

    state_.ghosts.clear();
    int spawn = maze_.ghostSpawn();
    state_.ghosts.push_back({0, GhostKind::BFS_CHASER, spawn, spawn, spawn, false, {}, {}});
    state_.ghosts.push_back({1, GhostKind::DFS_WANDERER,
                             maze_.idx(maze_.row(spawn), maze_.col(spawn) - 2),
                             spawn,
                             maze_.idx(maze_.row(spawn), maze_.col(spawn) - 2),
                             false, {}, {}});
    state_.ghosts.push_back({2, GhostKind::DIJKSTRA_SMART,
                             maze_.idx(maze_.row(spawn), maze_.col(spawn) + 2),
                             spawn,
                             maze_.idx(maze_.row(spawn), maze_.col(spawn) + 2),
                             false, {}, {}});
    state_.ghosts.push_back({3, GhostKind::GREEDY,
                             maze_.idx(maze_.row(spawn) - 1, maze_.col(spawn)),
                             spawn,
                             maze_.idx(maze_.row(spawn) - 1, maze_.col(spawn)),
                             false, {}, {}});

    collisions_.clear();
    collisions_.place(-1, state_.player);
    for (auto& g : state_.ghosts) collisions_.place(g.id, g.cell);

    pathCache_.clear();
}

void Game::setDesiredDirection(Direction d) {
    state_.desiredDir = d;
}

int Game::applyDirection(int cell, Direction d) const {
    int r = maze_.row(cell);
    int c = maze_.col(cell);
    int nr = r, nc = c;
    switch (d) {
        case Direction::UP:    nr -= 1; break;
        case Direction::DOWN:  nr += 1; break;
        case Direction::LEFT:  nc -= 1; break;
        case Direction::RIGHT: nc += 1; break;
        case Direction::NONE:  return cell;
    }
    if (nr < 0 || nr >= maze_.rows()) return cell;
    int target = maze_.wrap(nr, nc); // handles horizontal wrap
    if (!maze_.isWalkable(target, /*ghost=*/false)) return cell;
    return target;
}

Direction Game::directionTo(int from, int to) const {
    if (from == to) return Direction::NONE;
    std::pair<int,int> _drdc = Maze::dirBetween(from, to, maze_.cols()); int dr = _drdc.first; int dc = _drdc.second;
    if (dr == -1 && dc == 0) return Direction::UP;
    if (dr == 1  && dc == 0) return Direction::DOWN;
    if (dr == 0  && dc == -1) return Direction::LEFT;
    if (dr == 0  && dc == 1)  return Direction::RIGHT;
    return Direction::NONE;
}

void Game::stepPlayer() {
    // Try desired direction first, fall back to current direction.
    int newCell = state_.player;
    if (state_.desiredDir != Direction::NONE) {
        int t = applyDirection(state_.player, state_.desiredDir);
        if (t != state_.player) {
            newCell = t;
            state_.currentDir = state_.desiredDir;
        }
    }
    if (newCell == state_.player && state_.currentDir != Direction::NONE) {
        int t = applyDirection(state_.player, state_.currentDir);
        if (t != state_.player) newCell = t;
    }
    state_.player = newCell;
    collisions_.place(-1, state_.player);
}

void Game::eatAtPlayer() {
    int r = maze_.row(state_.player);
    int c = maze_.col(state_.player);
    auto t = maze_.typeAt(r, c);
    int basePoints = (state_.multiplierTicks > 0) ? 2 : 1;
    if (t == CellType::PELLET) {
        state_.score += 10 * basePoints;
        state_.pelletsEaten += 1;
        maze_.setType(r, c, CellType::EMPTY);
    } else if (t == CellType::POWER_PELLET) {
        state_.score += 50 * basePoints;
        state_.pelletsEaten += 1;
        maze_.setType(r, c, CellType::EMPTY);
        state_.frightenedActive = true;
        state_.frightenedTicks = 30;
        for (auto& g : state_.ghosts) g.frightened = true;
    }
    if (state_.pelletsEaten >= state_.totalPellets) {
        state_.win = true;
        state_.gameOver = true;
    }
}

int Game::ghostNextCell(Ghost& g) {
    if (state_.freezeTicks > 0) return g.cell;

    int target = state_.player;
    int next = g.cell;

    // If frightened, run away (negate target by reflection on the maze grid).
    if (g.frightened && state_.frightenedActive) {
        int pr = maze_.row(state_.player);
        int pc = maze_.col(state_.player);
        int gr = maze_.row(g.cell);
        int gc = maze_.col(g.cell);
        // pick the farthest neighbor from player by manhattan
        const auto& adj = maze_.ghostNeighbors(g.cell);
        int best = g.cell, bestDist = -1;
        for (int v : adj) {
            int vr = maze_.row(v), vc = maze_.col(v);
            int d = std::abs(vr - pr) + std::abs(vc - pc);
            if (d > bestDist) { bestDist = d; best = v; }
        }
        g.lastPath = {g.cell, best};
        g.visitedOrder = {g.cell};
        (void)gr; (void)gc;
        return best;
    }

    switch (g.kind) {
        case GhostKind::BFS_CHASER: {
            PathResult cached;
            if (!pathCache_.tryGet(g.cell, target, cached)) {
                cached = bfsShortestPath(maze_, g.cell, target);
                if (cached.found) pathCache_.put(g.cell, target, cached);
            }
            g.lastPath = cached.path;
            g.visitedOrder = cached.visitedOrder;
            if (cached.found && cached.path.size() >= 2) next = cached.path[1];
            state_.currentAlgorithm = "BFS";
            break;
        }
        case GhostKind::DFS_WANDERER: {
            // Visualize a shallow DFS exploration trail
            g.visitedOrder = dfsExploration(maze_, g.cell, 25);
            next = dfsRandomNextStep(maze_, g.cell, g.prev, rng_);
            g.lastPath = {g.cell, next};
            state_.currentAlgorithm = "DFS";
            break;
        }
        case GhostKind::DIJKSTRA_SMART: {
            // Treat cells very near power-pellets as dangerous
            std::vector<int> danger;
            for (int i = 0; i < maze_.size(); ++i) {
                if (maze_.typeAt(maze_.row(i), maze_.col(i)) == CellType::POWER_PELLET) {
                    danger.push_back(i);
                }
            }
            auto pr = dijkstraShortestPath(maze_, g.cell, target, danger);
            g.lastPath = pr.path;
            g.visitedOrder = pr.visitedOrder;
            if (pr.found && pr.path.size() >= 2) next = pr.path[1];
            state_.currentAlgorithm = "Dijkstra";
            break;
        }
        case GhostKind::GREEDY: {
            next = greedyNextStep(maze_, g.cell, target, g.prev);
            g.lastPath = {g.cell, next};
            g.visitedOrder = {g.cell, next};
            state_.currentAlgorithm = "Greedy";
            break;
        }
    }
    return next;
}

void Game::stepGhosts() {
    if (state_.freezeTicks > 0) return;

    // Path cache only valid for this tick (player moves)
    pathCache_.clear();

    for (auto& g : state_.ghosts) {
        int next = ghostNextCell(g);
        if (next != g.cell) {
            g.prev = g.cell;
            g.cell = next;
        }
        collisions_.place(g.id, g.cell);
    }
}

void Game::resolveCollisions() {
    int playerCell = state_.player;
    for (auto& g : state_.ghosts) {
        if (g.cell == playerCell) {
            if (state_.frightenedActive && g.frightened) {
                state_.score += 200;
                g.cell = g.spawn;
                g.frightened = false;
                collisions_.place(g.id, g.cell);
            } else if (state_.godmodeTicks > 0) {
                // godmode: shove ghost back to spawn
                g.cell = g.spawn;
                collisions_.place(g.id, g.cell);
            } else {
                state_.lives -= 1;
                if (state_.lives <= 0) {
                    state_.gameOver = true;
                } else {
                    // reset positions (but keep score / pellets)
                    state_.player = maze_.playerStart();
                    state_.currentDir = Direction::NONE;
                    state_.desiredDir = Direction::NONE;
                    for (auto& gg : state_.ghosts) {
                        gg.cell = gg.spawn;
                        gg.prev = gg.spawn;
                        gg.frightened = false;
                        collisions_.place(gg.id, gg.cell);
                    }
                    collisions_.place(-1, state_.player);
                }
                return;
            }
        }
    }
}

void Game::tick() {
    if (state_.gameOver) return;
    state_.tick += 1;

    // Player moves first, twice if speed-up
    int playerSubticks = (state_.speedTicks > 0) ? 2 : 1;
    for (int i = 0; i < playerSubticks; ++i) {
        stepPlayer();
        eatAtPlayer();
        if (state_.gameOver) return;
        // Check collisions between substeps so speed isn't a free pass
        resolveCollisions();
        if (state_.gameOver) return;
    }

    stepGhosts();
    resolveCollisions();

    // Decrement timers
    if (state_.speedTicks > 0) --state_.speedTicks;
    if (state_.freezeTicks > 0) --state_.freezeTicks;
    if (state_.multiplierTicks > 0) --state_.multiplierTicks;
    if (state_.godmodeTicks > 0) --state_.godmodeTicks;
    if (state_.frightenedTicks > 0) {
        --state_.frightenedTicks;
        if (state_.frightenedTicks == 0) {
            state_.frightenedActive = false;
            for (auto& g : state_.ghosts) g.frightened = false;
        }
    }
}

bool Game::applyCheat(const std::string& effect) {
    if (effect == "godmode") { state_.godmodeTicks    = 100; return true; }
    if (effect == "speed")   { state_.speedTicks      = 60;  return true; }
    if (effect == "freeze")  { state_.freezeTicks     = 60;  return true; }
    if (effect == "multi")   { state_.multiplierTicks = 100; return true; }
    return false;
}

void Game::applyPowerUp(const std::string& kind, int ticks) {
    if (kind == "speed")      state_.speedTicks      += ticks;
    else if (kind == "freeze")     state_.freezeTicks     += ticks;
    else if (kind == "multiplier") state_.multiplierTicks += ticks;
    else if (kind == "godmode")    state_.godmodeTicks    += ticks;
}

void Game::submitScore(const std::string& name) {
    leaderboard_.push_back({name, state_.score, state_.pelletsEaten});
    sortLeaderboard();
    if (leaderboard_.size() > 20) leaderboard_.resize(20);
}

void Game::quicksortLB(int lo, int hi) {
    if (lo >= hi) return;
    int pivotScore = leaderboard_[(lo + hi) / 2].score;
    int i = lo, j = hi;
    while (i <= j) {
        while (leaderboard_[i].score > pivotScore) ++i;
        while (leaderboard_[j].score < pivotScore) --j;
        if (i <= j) {
            std::swap(leaderboard_[i], leaderboard_[j]);
            ++i; --j;
        }
    }
    if (lo < j) quicksortLB(lo, j);
    if (i < hi) quicksortLB(i, hi);
}

void Game::sortLeaderboard() {
    if (leaderboard_.empty()) return;
    quicksortLB(0, static_cast<int>(leaderboard_.size()) - 1);
}

KnapsackResult Game::suggestPowerUps(int budget) const {
    std::vector<PowerUp> items = {
        {"speed",      30, 50},
        {"freeze",     40, 70},
        {"multiplier", 25, 40},
        {"godmode",    60, 90}
    };
    return optimizePowerUps(items, budget);
}

const char* Game::algorithmFor(GhostKind k) {
    switch (k) {
        case GhostKind::BFS_CHASER:     return "BFS";
        case GhostKind::DFS_WANDERER:   return "DFS";
        case GhostKind::DIJKSTRA_SMART: return "Dijkstra";
        case GhostKind::GREEDY:         return "Greedy";
    }
    return "?";
}

} // namespace tbye
