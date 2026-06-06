// dp.h - Dynamic programming module.
//   1) 0/1 Knapsack-style power-up optimization.
//   2) Memoized path caching across BFS/Dijkstra calls.
#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include "bfs.h" // PathResult

namespace tbye {

// ---------- Power-up optimization (0/1 knapsack) ---------------------------
struct PowerUp {
    std::string name;   // "speed" / "freeze" / "multiplier"
    int cost;           // how many "energy" units it consumes
    int value;          // points/utility weight (gameplay-tunable)
};

struct KnapsackResult {
    int bestValue = 0;
    std::vector<PowerUp> chosen;
};

// Picks the optimal subset of powerups under an energy budget using DP.
KnapsackResult optimizePowerUps(const std::vector<PowerUp>& items, int energyBudget);

// ---------- Memoized path cache --------------------------------------------
class PathCache {
public:
    bool tryGet(int src, int dst, PathResult& out) const;
    void put(int src, int dst, const PathResult& path);
    void clear();
    size_t size() const { return cache_.size(); }

private:
    static uint64_t key(int src, int dst) {
        return (static_cast<uint64_t>(static_cast<uint32_t>(src)) << 32)
             | static_cast<uint32_t>(dst);
    }
    std::unordered_map<uint64_t, PathResult> cache_;
};

} // namespace tbye
