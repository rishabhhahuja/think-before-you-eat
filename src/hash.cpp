// hash.cpp
#include "hash.h"

#include <algorithm>
#include <cstdint>

namespace tbye {

IntHashSet::IntHashSet(size_t initialCapacity) {
    size_t cap = 1;
    while (cap < initialCapacity) cap <<= 1;
    buckets_.assign(cap, Bucket{0, Slot::EMPTY});
}

size_t IntHashSet::probe(int key) const {
    uint64_t h = static_cast<uint64_t>(static_cast<uint32_t>(key));
    h = (h ^ (h >> 16)) * 0x85ebca6bULL;
    h = (h ^ (h >> 13)) * 0xc2b2ae35ULL;
    h =  h ^ (h >> 16);
    return static_cast<size_t>(h) & (buckets_.size() - 1);
}

bool IntHashSet::contains(int key) const {
    if (buckets_.empty()) return false;
    size_t i = probe(key);
    size_t mask = buckets_.size() - 1;
    for (size_t step = 0; step < buckets_.size(); ++step) {
        const auto& b = buckets_[i];
        if (b.state == Slot::EMPTY) return false;
        if (b.state == Slot::OCCUPIED && b.key == key) return true;
        i = (i + 1) & mask;
    }
    return false;
}

void IntHashSet::insert(int key) {
    rehashIfNeeded();
    size_t i = probe(key);
    size_t mask = buckets_.size() - 1;
    size_t firstTomb = SIZE_MAX;
    for (size_t step = 0; step < buckets_.size(); ++step) {
        auto& b = buckets_[i];
        if (b.state == Slot::EMPTY) {
            size_t target = (firstTomb != SIZE_MAX) ? firstTomb : i;
            buckets_[target] = {key, Slot::OCCUPIED};
            ++count_;
            return;
        }
        if (b.state == Slot::OCCUPIED && b.key == key) {
            return; // already present
        }
        if (b.state == Slot::TOMBSTONE && firstTomb == SIZE_MAX) {
            firstTomb = i;
        }
        i = (i + 1) & mask;
    }
    if (firstTomb != SIZE_MAX) {
        buckets_[firstTomb] = {key, Slot::OCCUPIED};
        ++count_;
    }
}

void IntHashSet::erase(int key) {
    if (buckets_.empty()) return;
    size_t i = probe(key);
    size_t mask = buckets_.size() - 1;
    for (size_t step = 0; step < buckets_.size(); ++step) {
        auto& b = buckets_[i];
        if (b.state == Slot::EMPTY) return;
        if (b.state == Slot::OCCUPIED && b.key == key) {
            b.state = Slot::TOMBSTONE;
            --count_;
            return;
        }
        i = (i + 1) & mask;
    }
}

void IntHashSet::clear() {
    for (auto& b : buckets_) b.state = Slot::EMPTY;
    count_ = 0;
}

void IntHashSet::rehashIfNeeded() {
    if (count_ * 2 < buckets_.size()) return;
    auto old = std::move(buckets_);
    buckets_.assign(old.size() * 2, Bucket{0, Slot::EMPTY});
    count_ = 0;
    for (auto& b : old) {
        if (b.state == Slot::OCCUPIED) insert(b.key);
    }
}

// ---------- CollisionTable -------------------------------------------------
void CollisionTable::clear() {
    entityToCell_.clear();
    cellToList_.clear();
}

void CollisionTable::place(int entityId, int cellIdx) {
    remove(entityId);
    entityToCell_[entityId] = cellIdx;
    cellToList_[cellIdx].push_back(entityId);
}

void CollisionTable::remove(int entityId) {
    auto it = entityToCell_.find(entityId);
    if (it == entityToCell_.end()) return;
    int cell = it->second;
    auto& vec = cellToList_[cell];
    vec.erase(std::remove(vec.begin(), vec.end(), entityId), vec.end());
    if (vec.empty()) cellToList_.erase(cell);
    entityToCell_.erase(it);
}

bool CollisionTable::collidesWithOther(int entityId) const {
    auto it = entityToCell_.find(entityId);
    if (it == entityToCell_.end()) return false;
    auto cit = cellToList_.find(it->second);
    if (cit == cellToList_.end()) return false;
    for (int e : cit->second) if (e != entityId) return true;
    return false;
}

int CollisionTable::cellOf(int entityId) const {
    auto it = entityToCell_.find(entityId);
    return it == entityToCell_.end() ? -1 : it->second;
}

std::vector<int> CollisionTable::entitiesAt(int cellIdx) const {
    auto it = cellToList_.find(cellIdx);
    if (it == cellToList_.end()) return {};
    return it->second;
}

} // namespace tbye
