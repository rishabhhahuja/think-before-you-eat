// dp.cpp
#include "dp.h"

#include <vector>
#include <algorithm>

namespace tbye {

KnapsackResult optimizePowerUps(const std::vector<PowerUp>& items, int budget) {
    KnapsackResult res;
    int n = static_cast<int>(items.size());
    if (n == 0 || budget <= 0) return res;

    // dp[i][w] = best value using first i items with capacity w
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(budget + 1, 0));
    for (int i = 1; i <= n; ++i) {
        for (int w = 0; w <= budget; ++w) {
            dp[i][w] = dp[i-1][w];
            int c = items[i-1].cost;
            if (c <= w) {
                dp[i][w] = std::max(dp[i][w], dp[i-1][w-c] + items[i-1].value);
            }
        }
    }
    res.bestValue = dp[n][budget];

    // Reconstruct chosen items
    int w = budget;
    for (int i = n; i >= 1; --i) {
        if (dp[i][w] != dp[i-1][w]) {
            res.chosen.push_back(items[i-1]);
            w -= items[i-1].cost;
        }
    }
    std::reverse(res.chosen.begin(), res.chosen.end());
    return res;
}

bool PathCache::tryGet(int src, int dst, PathResult& out) const {
    auto it = cache_.find(key(src, dst));
    if (it == cache_.end()) return false;
    out = it->second;
    return true;
}

void PathCache::put(int src, int dst, const PathResult& path) {
    cache_[key(src, dst)] = path;
}

void PathCache::clear() {
    cache_.clear();
}

} // namespace tbye
