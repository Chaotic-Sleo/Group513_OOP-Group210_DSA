#pragma once

/*
 * ============================================================================
 * DSA Core Engine: Open-Addressing Hash Table (Linear Probing + Tombstone)
 * ============================================================================
 * Access Pattern : Exact key lookup, unique-key insertion, key deletion,
 *                  and frequency/counter updates (MC1 & SR2).
 * Time Complexity:
 *   - insert / insertOrAssign / find / contains / remove:
 *       Average O(1) (load factor + tombstone ratio < 0.50, polynomial hash)
 *       Worst   O(N) (adversarial hash collision clustering)
 *   - rehash: O(Capacity) amortized O(1) per insertion
 * Auxiliary Space: O(Capacity) contiguous slot array with unique_ptr entries.
 * Memory Contract: Manual new[] / delete[] with complete Rule of Five.
 * ============================================================================
 */

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dsa {

template <typename K>
struct DefaultHash;

template <>
struct DefaultHash<std::string> {
    std::size_t operator()(const std::string& key) const {
        // Polynomial rolling hash (base 31)
        std::size_t hash = 0;
        for (char ch : key) {
            hash = hash * 31 + static_cast<unsigned char>(ch);
        }
        return hash;
    }
};

template <>
struct DefaultHash<int> {
    std::size_t operator()(int key) const {
        return static_cast<std::size_t>(key);
    }
};

template <>
struct DefaultHash<long long> {
    std::size_t operator()(long long key) const {
        return static_cast<std::size_t>(key);
    }
};

template <>
struct DefaultHash<std::size_t> {
    std::size_t operator()(std::size_t key) const {
        return key;
    }
};

template <typename K, typename V, typename Hasher = DefaultHash<K>>
class HashTable {
public:
    static constexpr std::size_t kDefaultCapacity = 16;

    explicit HashTable(std::size_t initialCapacity = kDefaultCapacity, Hasher hasher = Hasher())
        : slots_(nullptr),
          capacity_(normalizeCapacity(initialCapacity)),
          size_(0),
          tombstones_(0),
          hasher_(std::move(hasher)) {
        slots_ = new Slot[capacity_];
    }

    ~HashTable() {
        delete[] slots_;
        slots_ = nullptr;
        capacity_ = 0;
        size_ = 0;
        tombstones_ = 0;
    }

    HashTable(const HashTable& other)
        : slots_(cloneSlots(other.slots_, other.capacity_)),
          capacity_(other.capacity_),
          size_(other.size_),
          tombstones_(other.tombstones_),
          hasher_(other.hasher_) {}

    HashTable& operator=(const HashTable& other) {
        if (this == &other) {
            return *this;
        }
        Slot* fresh = cloneSlots(other.slots_, other.capacity_);
        delete[] slots_;
        slots_ = fresh;
        capacity_ = other.capacity_;
        size_ = other.size_;
        tombstones_ = other.tombstones_;
        hasher_ = other.hasher_;
        return *this;
    }

    HashTable(HashTable&& other)
        : slots_(other.slots_),
          capacity_(other.capacity_),
          size_(other.size_),
          tombstones_(other.tombstones_),
          hasher_(std::move(other.hasher_)) {
        other.slots_ = nullptr;
        other.capacity_ = 0;
        other.size_ = 0;
        other.tombstones_ = 0;
    }

    HashTable& operator=(HashTable&& other) {
        if (this == &other) {
            return *this;
        }
        delete[] slots_;
        slots_ = other.slots_;
        capacity_ = other.capacity_;
        size_ = other.size_;
        tombstones_ = other.tombstones_;
        hasher_ = std::move(other.hasher_);

        other.slots_ = nullptr;
        other.capacity_ = 0;
        other.size_ = 0;
        other.tombstones_ = 0;
        return *this;
    }

    bool insert(const K& key, V value) {
        if (capacity_ == 0) {
            rehash(kDefaultCapacity);
        }

        const ProbeResult probe = probeKey(key);
        if (probe.found) {
            return false;
        }

        if (needsRehashForNewEntry()) {
            rehash(nextCapacityForRehash());
            return insertIntoCurrentTable(key, std::move(value));
        }

        placeNewEntry(probe.insertIndex, key, std::move(value));
        return true;
    }

    // Inserts new key-value pair (returns true) or overwrites existing value (returns false).
    bool insertOrAssign(const K& key, V value) {
        if (capacity_ == 0) {
            rehash(kDefaultCapacity);
        }

        const ProbeResult probe = probeKey(key);
        if (probe.found) {
            slots_[probe.foundIndex].entry->value = std::move(value);
            return false;
        }

        if (needsRehashForNewEntry()) {
            rehash(nextCapacityForRehash());
            return insertIntoCurrentTable(key, std::move(value));
        }

        placeNewEntry(probe.insertIndex, key, std::move(value));
        return true;
    }

    V* find(const K& key) {
        if (capacity_ == 0 || size_ == 0) {
            return nullptr;
        }
        const ProbeResult probe = probeKey(key);
        if (!probe.found) {
            return nullptr;
        }
        return &(slots_[probe.foundIndex].entry->value);
    }

    const V* find(const K& key) const {
        if (capacity_ == 0 || size_ == 0) {
            return nullptr;
        }
        const ProbeResult probe = probeKey(key);
        if (!probe.found) {
            return nullptr;
        }
        return &(slots_[probe.foundIndex].entry->value);
    }

    bool contains(const K& key) const {
        return find(key) != nullptr;
    }

    bool remove(const K& key) {
        if (capacity_ == 0 || size_ == 0) {
            return false;
        }
        const ProbeResult probe = probeKey(key);
        if (!probe.found) {
            return false;
        }

        Slot& target = slots_[probe.foundIndex];
        target.entry.reset();
        target.state = DELETED;
        --size_;
        ++tombstones_;
        return true;
    }

    void clear() {
        if (slots_ != nullptr) {
            for (std::size_t i = 0; i < capacity_; ++i) {
                if (slots_[i].state != EMPTY) {
                    slots_[i].entry.reset();
                    slots_[i].state = EMPTY;
                }
            }
        }
        size_ = 0;
        tombstones_ = 0;
    }

    void reserve(std::size_t expectedElements) {
        // Keep load factor below 0.50 without rehashing during bulk load.
        const std::size_t requiredCap = expectedElements * 2 + 1;
        std::size_t targetCap = capacity_ == 0 ? kDefaultCapacity : capacity_;
        while (targetCap < requiredCap) {
            if (targetCap > (static_cast<std::size_t>(-1) / 2)) {
                throw std::runtime_error("HashTable capacity overflow");
            }
            targetCap *= 2;
        }
        if (targetCap > capacity_) {
            rehash(targetCap);
        }
    }

    std::vector<std::pair<K, V>> entries() const {
        std::vector<std::pair<K, V>> result;
        result.reserve(size_);
        if (slots_ == nullptr || size_ == 0) {
            return result;
        }
        for (std::size_t i = 0; i < capacity_; ++i) {
            if (slots_[i].state == OCCUPIED) {
                result.push_back(std::make_pair(slots_[i].entry->key, slots_[i].entry->value));
            }
        }
        return result;
    }

    std::size_t size() const {
        return size_;
    }

    std::size_t capacity() const {
        return capacity_;
    }

    std::size_t tombstoneCount() const {
        return tombstones_;
    }

    bool empty() const {
        return size_ == 0;
    }

    double loadFactor() const {
        if (capacity_ == 0) {
            return 0.0;
        }
        return static_cast<double>(size_) / static_cast<double>(capacity_);
    }

private:
    static constexpr int EMPTY = 0;
    static constexpr int OCCUPIED = 1;
    static constexpr int DELETED = 2;

    struct Entry {
        K key;
        V value;

        Entry(const K& k, V v) : key(k), value(std::move(v)) {}
    };

    struct Slot {
        int state = EMPTY;
        std::unique_ptr<Entry> entry;
    };

    struct ProbeResult {
        bool found = false;
        std::size_t foundIndex = 0;
        std::size_t insertIndex = 0;
    };

    static Slot* cloneSlots(const Slot* source, std::size_t cap) {
        if (cap == 0 || source == nullptr) {
            return nullptr;
        }
        Slot* fresh = new Slot[cap];
        try {
            for (std::size_t i = 0; i < cap; ++i) {
                fresh[i].state = source[i].state;
                if (source[i].entry != nullptr) {
                    fresh[i].entry = std::make_unique<Entry>(*source[i].entry);
                }
            }
        } catch (...) {
            delete[] fresh;
            throw;
        }
        return fresh;
    }

    static std::size_t normalizeCapacity(std::size_t requested) {
        std::size_t cap = kDefaultCapacity;
        while (cap < requested) {
            if (cap > (static_cast<std::size_t>(-1) / 2)) {
                throw std::runtime_error("HashTable capacity overflow");
            }
            cap *= 2;
        }
        return cap;
    }

    std::size_t startIndex(const K& key) const {
        return hasher_(key) % capacity_;
    }

    ProbeResult probeKey(const K& key) const {
        const std::size_t start = startIndex(key);
        std::size_t firstTombstone = capacity_;

        for (std::size_t step = 0; step < capacity_; ++step) {
            const std::size_t idx = (start + step) % capacity_;
            const Slot& slot = slots_[idx];

            if (slot.state == EMPTY) {
                const std::size_t target = (firstTombstone < capacity_) ? firstTombstone : idx;
                return ProbeResult{false, 0, target};
            }
            if (slot.state == DELETED) {
                if (firstTombstone == capacity_) {
                    firstTombstone = idx;
                }
            } else if (slot.entry->key == key) {
                return ProbeResult{true, idx, idx};
            }
        }

        if (firstTombstone < capacity_) {
            return ProbeResult{false, 0, firstTombstone};
        }
        throw std::runtime_error("HashTable probe exhausted all slots");
    }

    bool needsRehashForNewEntry() const {
        // Rehash at textbook Open Addressing threshold alpha = 0.50 (including tombstones).
        return (size_ + tombstones_ + 1) * 2 >= capacity_;
    }

    std::size_t nextCapacityForRehash() const {
        // Grow only when live occupancy reaches >= 25%; otherwise rehash in-place to clear tombstones.
        if ((size_ + 1) * 4 >= capacity_) {
            if (capacity_ > (static_cast<std::size_t>(-1) / 2)) {
                throw std::runtime_error("HashTable capacity overflow");
            }
            return capacity_ * 2;
        }
        return capacity_;
    }

    void placeNewEntry(std::size_t idx, const K& key, V&& value) {
        Slot& target = slots_[idx];
        if (target.state == DELETED) {
            --tombstones_;
        }
        target.entry = std::make_unique<Entry>(key, std::move(value));
        target.state = OCCUPIED;
        ++size_;
    }

    bool insertIntoCurrentTable(const K& key, V&& value) {
        const ProbeResult probe = probeKey(key);
        if (probe.found) {
            return false;
        }
        placeNewEntry(probe.insertIndex, key, std::move(value));
        return true;
    }

    void rehash(std::size_t newCapacity) {
        Slot* oldSlots = slots_;
        const std::size_t oldCapacity = capacity_;

        Slot* newSlots = new Slot[newCapacity];
        slots_ = newSlots;
        capacity_ = newCapacity;
        size_ = 0;
        tombstones_ = 0;

        try {
            if (oldSlots != nullptr) {
                for (std::size_t i = 0; i < oldCapacity; ++i) {
                    if (oldSlots[i].state == OCCUPIED) {
                        const ProbeResult probe = probeKey(oldSlots[i].entry->key);
                        Slot& dest = slots_[probe.insertIndex];
                        dest.entry = std::move(oldSlots[i].entry);
                        dest.state = OCCUPIED;
                        ++size_;
                    }
                }
            }
        } catch (...) {
            delete[] slots_;
            slots_ = oldSlots;
            capacity_ = oldCapacity;
            throw;
        }

        delete[] oldSlots;
    }

    Slot* slots_;
    std::size_t capacity_;
    std::size_t size_;
    std::size_t tombstones_;
    Hasher hasher_;
};

}  // namespace dsa
