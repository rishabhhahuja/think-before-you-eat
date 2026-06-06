// strmatch.h - String matching for cheat code detection (KMP).
#pragma once

#include <string>
#include <vector>

namespace tbye {

// Builds the KMP failure-function ("pi" array) for `pattern`.
std::vector<int> kmpFailure(const std::string& pattern);

// Returns true if `pattern` occurs anywhere in `text` (KMP O(n+m)).
bool kmpContains(const std::string& text, const std::string& pattern);

// Returns the byte offset of the first occurrence, or -1 if not found.
int kmpFind(const std::string& text, const std::string& pattern);

// Cheat code definition.
struct CheatCode {
    std::string code;     // e.g. "GODMODE"
    std::string effect;   // e.g. "godmode" / "speed" / "freeze" / "multi"
    std::string label;    // human readable
};

// All cheat codes recognized by the game.
const std::vector<CheatCode>& cheatCodes();

// Detects a cheat code inside an arbitrary input string. Returns the matching
// effect ("godmode" / "speed" / "freeze" / "multi") or empty string if none.
std::string detectCheat(const std::string& input);

} // namespace tbye
