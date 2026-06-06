// maze.cpp
#include "maze.h"

#include <stdexcept>

namespace tbye {

namespace {
// 21 rows x 21 cols. Symmetric, classic-feel maze.
//   # = wall
//   . = pellet
//   o = power pellet
//   space = empty corridor
//   - = ghost-house door (walkable for ghosts only)
//   P = pacman start (treated as empty)
//   G = ghost spawn (treated as empty)
//   T = horizontal tunnel marker (treated as empty + wraps)
const std::vector<std::string> kDefaultLayout = {
    "#####################", // 0
    "#.........#.........#", // 1
    "#o###.###.#.###.###o#", // 2
    "#.###.###.#.###.###.#", // 3
    "#...................#", // 4
    "#.###.#.#####.#.###.#", // 5
    "#.....#...#...#.....#", // 6
    "#####.### # ###.#####", // 7
    "    #.#       #.#    ", // 8
    "#####.# ##-## #.#####", // 9
    "T    .  # G #  .    T", // 10  (tunnel row)
    "#####.# ##### #.#####", // 11
    "    #.#       #.#    ", // 12
    "#####.# ##### #.#####", // 13
    "#.........#.........#", // 14
    "#.###.###.#.###.###.#", // 15
    "#o..#.....P.....#..o#", // 16
    "###.#.#.#####.#.#.###", // 17
    "#.....#...#...#.....#", // 18
    "#.#######.#.#######.#", // 19
    "#####################"  // 20
};
} // namespace

const std::vector<std::string>& defaultLayout() {
    return kDefaultLayout;
}

Maze::Maze() : Maze(kDefaultLayout) {}

Maze::Maze(const std::vector<std::string>& layout) {
    if (layout.empty()) throw std::runtime_error("Empty maze layout");
    rows_ = static_cast<int>(layout.size());
    cols_ = static_cast<int>(layout[0].size());
    cells_.assign(rows_ * cols_, Cell{CellType::WALL});

    for (int r = 0; r < rows_; ++r) {
        const auto& line = layout[r];
        for (int c = 0; c < cols_; ++c) {
            char ch = (c < static_cast<int>(line.size())) ? line[c] : '#';
            switch (ch) {
                case '#': cells_[idx(r, c)].type = CellType::WALL; break;
                case '.': cells_[idx(r, c)].type = CellType::PELLET; break;
                case 'o': cells_[idx(r, c)].type = CellType::POWER_PELLET; break;
                case '-': cells_[idx(r, c)].type = CellType::DOOR; break;
                case 'P':
                    cells_[idx(r, c)].type = CellType::EMPTY;
                    playerStart_ = idx(r, c);
                    break;
                case 'G':
                    cells_[idx(r, c)].type = CellType::EMPTY;
                    ghostSpawn_ = idx(r, c);
                    break;
                case 'T':
                case ' ':
                default:
                    cells_[idx(r, c)].type = CellType::EMPTY;
                    break;
            }
        }
    }
    countPellets();
    buildAdjacency();
}

void Maze::countPellets() {
    totalPellets_ = 0;
    for (const auto& cell : cells_) {
        if (cell.type == CellType::PELLET || cell.type == CellType::POWER_PELLET) {
            ++totalPellets_;
        }
    }
}

bool Maze::isWalkable(int i, bool ghost) const {
    if (i < 0 || i >= size()) return false;
    auto t = cells_[i].type;
    if (t == CellType::WALL) return false;
    if (t == CellType::DOOR) return ghost;
    return true;
}

int Maze::wrap(int r, int c) const {
    if (c < 0) c = cols_ - 1;
    if (c >= cols_) c = 0;
    if (r < 0) r = rows_ - 1;
    if (r >= rows_) r = 0;
    return idx(r, c);
}

void Maze::buildAdjacency() {
    adj_.assign(size(), {});
    ghostAdj_.assign(size(), {});

    static const int dr[4] = {-1, 1, 0, 0};
    static const int dc[4] = {0, 0, -1, 1};

    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            int u = idx(r, c);
            if (cells_[u].type == CellType::WALL) continue;
            for (int k = 0; k < 4; ++k) {
                int nr = r + dr[k];
                int nc = c + dc[k];
                int v;
                if (nr < 0 || nr >= rows_) continue;
                if (nc < 0 || nc >= cols_) {
                    // tunnel wrap on horizontal edges
                    v = wrap(nr, nc);
                } else {
                    v = idx(nr, nc);
                }
                if (cells_[v].type != CellType::WALL && cells_[v].type != CellType::DOOR) {
                    adj_[u].push_back(v);
                }
                if (cells_[v].type != CellType::WALL) {
                    ghostAdj_[u].push_back(v);
                }
            }
        }
    }
}

std::pair<int,int> Maze::dirBetween(int fromIdx, int toIdx, int cols) {
    int fr = fromIdx / cols;
    int fc = fromIdx % cols;
    int tr = toIdx / cols;
    int tc = toIdx % cols;
    int dr = tr - fr;
    int dc = tc - fc;
    // handle horizontal wrap (large dc)
    if (dc > 1) dc = -1;
    else if (dc < -1) dc = 1;
    if (dr > 1) dr = -1;
    else if (dr < -1) dr = 1;
    return {dr, dc};
}

std::string Maze::encodeLayout() const {
    std::string out;
    out.reserve((cols_ + 1) * rows_);
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            switch (cells_[idx(r, c)].type) {
                case CellType::WALL: out.push_back('#'); break;
                case CellType::PELLET: out.push_back('.'); break;
                case CellType::POWER_PELLET: out.push_back('o'); break;
                case CellType::DOOR: out.push_back('-'); break;
                case CellType::EMPTY: out.push_back(' '); break;
            }
        }
        if (r + 1 < rows_) out.push_back('\n');
    }
    return out;
}

} // namespace tbye
