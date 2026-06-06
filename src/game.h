// game.h - Game engine: state, ticking, leaderboard, power-ups.
#pragma once

#include <random>
#include <string>
#include <vector>
#include "maze.h"
#include "hash.h"
#include "dp.h"

namespace tbye {

enum class Direction : uint8_t { NONE, UP, DOWN, LEFT, RIGHT };

enum class GhostKind : uint8_t {
    BFS_CHASER,
    DFS_WANDERER,
    DIJKSTRA_SMART,
    GREEDY
};

struct Ghost {
    int id;
    GhostKind kind;
    int cell;       // current cell
    int prev;       // previous cell (for non-reversal heuristics)
    int spawn;      // spawn cell
    bool frightened = false;
    std::vector<int> lastPath;     // for visualization
    std::vector<int> visitedOrder; // for visualization
};

struct LeaderboardEntry {
    std::string name;
    int score;
    int pelletsEaten;
};

struct GameState {
    int score = 0;
    int lives = 3;
    int pelletsEaten = 0;
    int totalPellets = 0;
    int tick = 0;
    bool gameOver = false;
    bool win = false;

    // Power-up timers (ticks remaining)
    int speedTicks = 0;
    int freezeTicks = 0;
    int multiplierTicks = 0;
    int godmodeTicks = 0;
    bool frightenedActive = false;
    int  frightenedTicks = 0;

    int player = 0;
    Direction desiredDir = Direction::NONE;
    Direction currentDir = Direction::NONE;
    std::vector<Ghost> ghosts;
    std::string currentAlgorithm; // last algorithm used (for UI)
};

class Game {
public:
    Game();
    void reset();

    // ----- Player input -----
    void setDesiredDirection(Direction d);

    // ----- Tick the world -----
    // Advances player + ghosts by one step. Optionally specifies how many
    // sub-ticks the player gets (1 normally, 2 with speedup).
    void tick();

    // ----- Cheats / power-ups -----
    bool applyCheat(const std::string& effect); // "godmode" / "speed" / "freeze" / "multi"
    void applyPowerUp(const std::string& kind, int ticks);

    // ----- Leaderboard -----
    void submitScore(const std::string& name);
    const std::vector<LeaderboardEntry>& leaderboard() const { return leaderboard_; }
    void sortLeaderboard(); // quick sort by score (desc)

    // ----- Accessors -----
    const Maze& maze() const { return maze_; }
    Maze& maze() { return maze_; }
    const GameState& state() const { return state_; }
    GameState& state() { return state_; }

    // For visualization: last algorithm path/visited per ghost.
    const Ghost& ghost(size_t i) const { return state_.ghosts[i]; }

    PathCache& pathCache() { return pathCache_; }

    // Suggested powerup pickups via DP (not modifying state, just reporting).
    KnapsackResult suggestPowerUps(int budget) const;

    static const char* algorithmFor(GhostKind k);

private:
    Maze maze_;
    GameState state_;
    PathCache pathCache_;
    CollisionTable collisions_;
    std::vector<LeaderboardEntry> leaderboard_;
    std::mt19937 rng_;

    void stepPlayer();
    void stepGhosts();
    void resolveCollisions();
    void eatAtPlayer();
    int  ghostNextCell(Ghost& g);
    int  applyDirection(int cell, Direction d) const;
    Direction directionTo(int from, int to) const;

    // Quick sort for leaderboard (descending by score).
    void quicksortLB(int lo, int hi);
};

} // namespace tbye
