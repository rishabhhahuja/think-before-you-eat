// maze.h
// -----------------------------------------------------------------------------
// Maze representation as a graph (adjacency list).
// Cells are indexed by row * cols + col. Walkable cells are connected to their
// 4-directional neighbors. Walls are nodes with no edges.
// -----------------------------------------------------------------------------
#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace tbye {

enum class CellType : uint8_t {
    WALL = 0,
    EMPTY = 1,
    PELLET = 2,
    POWER_PELLET = 3,
    DOOR = 4   // ghost-house door, walkable for ghosts only
};

struct Cell {
    CellType type;
};

class Maze {
public:
    Maze();
    explicit Maze(const std::vector<std::string>& layout);

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    int size() const { return rows_ * cols_; }

    int idx(int r, int c) const { return r * cols_ + c; }
    int row(int i) const { return i / cols_; }
    int col(int i) const { return i % cols_; }
    bool inBounds(int r, int c) const { return r >= 0 && r < rows_ && c >= 0 && c < cols_; }

    CellType typeAt(int r, int c) const { return cells_[idx(r, c)].type; }
    void setType(int r, int c, CellType t) { cells_[idx(r, c)].type = t; }

    bool isWall(int i) const { return cells_[i].type == CellType::WALL; }
    bool isWalkable(int i, bool ghost = false) const;

    // Adjacency list neighbors (only walkable edges).
    const std::vector<int>& neighbors(int i) const { return adj_[i]; }
    const std::vector<int>& ghostNeighbors(int i) const { return ghostAdj_[i]; }

    // Wrap horizontal tunnels (the rows that have an opening on the left and right).
    int wrap(int r, int c) const;

    int totalPellets() const { return totalPellets_; }
    void countPellets();

    int playerStart() const { return playerStart_; }
    int ghostSpawn() const { return ghostSpawn_; }

    // Returns dr,dc step to move from a -> b if adjacent, else (0,0).
    static std::pair<int,int> dirBetween(int fromIdx, int toIdx, int cols);

    // Encode to a string for clients (rows joined by '\n').
    std::string encodeLayout() const;

private:
    int rows_ = 0;
    int cols_ = 0;
    int totalPellets_ = 0;
    int playerStart_ = 0;
    int ghostSpawn_ = 0;
    std::vector<Cell> cells_;
    std::vector<std::vector<int>> adj_;
    std::vector<std::vector<int>> ghostAdj_;

    void buildAdjacency();
};

// Default classic-style 21x21 maze layout.
const std::vector<std::string>& defaultLayout();

} // namespace tbye
