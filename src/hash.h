// hash.h - Custom hash table for visited-node tracking and collision lookups.
//
// We implement an open-addressing (linear probing) hash table from scratch in
// addition to providing helpers that wrap std::unordered_map for collision
// detection between game entities.
#pragma once

#include <vector>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace tbye {

// ---------- Custom open-addressing int->bool hash set ----------------------
class IntHashSet {
public:
    explicit IntHashSet(size_t initialCapacity = 16);

    bool contains(int key) const;
    void insert(int key);
    void erase(int key);
    void clear();
    size_t size() const { return count_; }

private:
    enum class Slot : uint8_t { EMPTY, OCCUPIED, TOMBSTONE };

    struct Bucket { int key; Slot state; };

    void rehashIfNeeded();
    size_t probe(int key) const;

    std::vector<Bucket> buckets_;
    size_t count_ = 0;
};

// Simple hash for two-int positional collision lookup.
inline uint64_t hashPair(int a, int b) {
    // splitmix-ish mix
    uint64_t x = (static_cast<uint64_t>(static_cast<uint32_t>(a)) << 32)
               | static_cast<uint32_t>(b);
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    x =  x ^ (x >> 31);
    return x;
}

// ---------- Collision table ------------------------------------------------
// Maps cell index -> set of entity ids occupying it. Used to detect
// pacman-vs-ghost collisions in O(1).
class CollisionTable {
public:
    void clear();
    void place(int entityId, int cellIdx);
    void remove(int entityId);

    // Returns true if any other entity occupies the same cell as `entityId`.
    bool collidesWithOther(int entityId) const;
    int  cellOf(int entityId) const;
    std::vector<int> entitiesAt(int cellIdx) const;

private:
    std::unordered_map<int,int> entityToCell_;            // entity -> cell
    std::unordered_map<int,std::vector<int>> cellToList_; // cell -> entities
};

} // namespace tbye
