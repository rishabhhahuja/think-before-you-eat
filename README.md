# Think Before You Eat: The Algorithmic Pac-Man

An interactive Pac-Man-inspired game that doubles as a **DAA (Design and Analysis of Algorithms) visualizer**.
The maze is stored as a graph (adjacency list). Each ghost is driven by a different algorithm,
and the path/visited-node overlays let you literally watch BFS, DFS, Dijkstra, and a Greedy heuristic
fight to catch you in real time.

The backend is written in modular C++17 with no external libraries (POSIX sockets / Winsock only).
The frontend is plain HTML / CSS / vanilla JS. They talk to each other over a small JSON HTTP API.

---

## Algorithms implemented (Algorithm Engine Layer)

| Module        | Purpose                                              | File |
|---------------|------------------------------------------------------|------|
| BFS           | Shortest-path ghost chasing (unweighted)             | `src/bfs.cpp` |
| DFS           | Random wandering ghost & exploration trail           | `src/dfs.cpp` |
| Dijkstra      | Smart ghost (weighted graph, avoids power pellets)   | `src/dijkstra.cpp` |
| Greedy        | Manhattan-greedy ghost (locally optimal moves)       | `src/greedy.cpp` |
| DP            | Knapsack power-up optimization + memoized path cache | `src/dp.cpp` |
| Hashing       | Custom open-addressing set + collision table         | `src/hash.cpp` |
| String Match  | KMP-based cheat code detection                       | `src/strmatch.cpp` |
| Sorting       | Quick-sort for the leaderboard                       | `src/game.cpp` (`Game::quicksortLB`) |

Cheat codes (KMP detected anywhere in the input string):

- `GODMODE` — invulnerability for 100 ticks
- `SPEEDUP` — Pac-Man moves twice per tick for 60 ticks
- `FREEZE`  — ghosts don't move for 60 ticks
- `MULTI`   — score multiplier x2 for 100 ticks

---

## Project layout

```
.
├── CMakeLists.txt
├── Makefile
├── README.md
├── src/
│   ├── main.cpp          # Entry point + HTTP routes
│   ├── maze.{h,cpp}      # Graph maze (adjacency list)
│   ├── bfs.{h,cpp}
│   ├── dfs.{h,cpp}
│   ├── dijkstra.{h,cpp}
│   ├── dp.{h,cpp}
│   ├── greedy.{h,cpp}
│   ├── hash.{h,cpp}
│   ├── strmatch.{h,cpp}
│   ├── game.{h,cpp}      # Game engine + leaderboard + power-ups
│   ├── server.{h,cpp}    # Tiny HTTP server (sockets)
└── frontend/
    ├── index.html
    ├── style.css
    └── script.js
```

---

## Build & run

### Option A — CMake (recommended)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/pacman_server          # Linux/macOS
build\Release\pacman_server.exe  # Windows (MSVC)
```

### Option B — GCC / Clang directly

```bash
make
./pacman_server
```

### Option C — One-liner with g++

```bash
g++ -std=c++17 -O2 -Isrc src/*.cpp -o pacman_server
./pacman_server
```

On Windows with MinGW you must add `-lws2_32`:

```bash
g++ -std=c++17 -O2 -Isrc src/*.cpp -o pacman_server.exe -lws2_32
```

The server binds to **port 8080** by default. Override with `--port 9000`.

---

## Play

1. Start the server (instructions above).
2. Open <http://localhost:8080/> in any modern browser.
3. Use the **arrow keys** (or WASD) to move Pac-Man.
   - **Space** pauses the game.
   - **R** restarts.
4. Toggle "Show algorithm paths" / "Show visited nodes" in the side panel
   to watch BFS / DFS / Dijkstra explore the graph in real time.
5. Type a cheat code in the cheat box (try `GODMODE`, `SPEEDUP`, `FREEZE`, `MULTI`).
   The cheat box uses **KMP**, so the cheat just has to appear anywhere in your input —
   `xxGODMODExx` works too.
6. Submit your score to the sorted leaderboard (Quick Sort).

---

## HTTP API

| Method | Endpoint                                     | Description |
|--------|----------------------------------------------|-------------|
| GET    | `/api/state`                                 | Current full game state. |
| POST   | `/api/game-state` `{"direction":"UP","tick":true}` | Set desired direction and advance one tick. |
| GET    | `/api/next-move?from=R,C&to=R,C&algo=bfs\|dfs\|dijkstra\|greedy` | Returns path + visited order + next move. |
| POST   | `/api/cheat-input` `{"code":"GODMODE"}`       | KMP-validate and apply a cheat. |
| GET    | `/api/leaderboard`                            | Sorted leaderboard (Quick Sort). |
| POST   | `/api/submit-score` `{"name":"Naman"}`        | Submit current score. |
| POST   | `/api/reset`                                  | Reset the game. |
| GET    | `/api/suggest-powerups?budget=60`             | Returns the 0/1-knapsack-optimal power-up subset. |

All responses are JSON. CORS is open (`Access-Control-Allow-Origin: *`).

---

## Visualization legend

- Yellow circle = Pac-Man.
- Each ghost has a colored line tracing its current algorithmic path:
  - **Red** = BFS chaser
  - **Orange** = DFS wanderer
  - **Cyan** = Dijkstra smart
  - **Purple** = Greedy
- The faded squares are the cells each algorithm has *visited* during this tick.
- Power-pellet eating turns ghosts blue (frightened). They flee using the same
  graph, just with an inverted distance heuristic.

---

## Example gameplay

```
$ ./pacman_server
[tbye] Think Before You Eat - listening on port 8080
  Open http://localhost:8080/ in your browser.

# In your browser:
#   Arrow keys -> move pacman
#   Watch the red BFS path stretch toward you
#   Eat a power pellet to scatter the ghosts (blue)
#   Type "speedup" in the cheat box -> Pac-Man double-steps for 60 ticks
#   Submit name "Naman" -> appears at the top of the leaderboard
```

---

## Notes / design

- Maze is parsed once into both a `walkable` adjacency list and a `ghost`
  adjacency list (which additionally allows the ghost-house door).
- Horizontal tunnel rows wrap left/right.
- `PathCache` memoizes BFS/Dijkstra results within a single tick so multiple
  ghosts asking for the same `(src, dst)` pay only once. The cache is cleared
  every tick because the player moves.
- Hash collision detection is O(1) and is used between Pac-Man and ghosts.
- Quicksort is used for the leaderboard ranking (`Game::quicksortLB`) and the
  Knapsack DP (`optimizePowerUps`) is exposed via `/api/suggest-powerups` so
  you can experiment with it in the browser console.

Have fun! :video_game:
