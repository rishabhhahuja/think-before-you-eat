// strmatch.cpp
#include "strmatch.h"

#include <cctype>
#include <algorithm>

namespace tbye {

std::vector<int> kmpFailure(const std::string& pattern) {
    int m = static_cast<int>(pattern.size());
    std::vector<int> pi(m, 0);
    int k = 0;
    for (int i = 1; i < m; ++i) {
        while (k > 0 && pattern[k] != pattern[i]) k = pi[k-1];
        if (pattern[k] == pattern[i]) ++k;
        pi[i] = k;
    }
    return pi;
}

int kmpFind(const std::string& text, const std::string& pattern) {
    if (pattern.empty()) return 0;
    auto pi = kmpFailure(pattern);
    int n = static_cast<int>(text.size());
    int m = static_cast<int>(pattern.size());
    int q = 0;
    for (int i = 0; i < n; ++i) {
        while (q > 0 && pattern[q] != text[i]) q = pi[q-1];
        if (pattern[q] == text[i]) ++q;
        if (q == m) return i - m + 1;
    }
    return -1;
}

bool kmpContains(const std::string& text, const std::string& pattern) {
    return kmpFind(text, pattern) >= 0;
}

namespace {
std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return static_cast<char>(std::toupper(c)); });
    return s;
}

const std::vector<CheatCode> kCheatCodes = {
    {"GODMODE", "godmode",  "Invulnerability"},
    {"SPEEDUP", "speed",    "Speed Boost"},
    {"FREEZE",  "freeze",   "Freeze Ghosts"},
    {"MULTI",   "multi",    "Score x2"}
};
} // namespace

const std::vector<CheatCode>& cheatCodes() { return kCheatCodes; }

std::string detectCheat(const std::string& input) {
    std::string text = toUpper(input);
    for (const auto& cc : kCheatCodes) {
        if (kmpContains(text, cc.code)) {
            return cc.effect;
        }
    }
    return "";
}

} // namespace tbye
