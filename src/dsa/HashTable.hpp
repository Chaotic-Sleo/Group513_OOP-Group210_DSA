#pragma once

/*
 * ============================================================================
 * DSA Core Engine: Open-Addressing Hash Table (Linear Probing + Tombstone)
 * ============================================================================
 * Access Pattern : Exact key lookup, unique-key insertion, key deletion,
 *                  and frequency/counter updates (MC1 & SR2).
 * Time Complexity:
 *   - insert / insertOrAssign / find / contains / remove:
 *       Average O(1) (with max load factor < 0.70 and FNV-1a / SplitMix64)
 *       Worst   O(N) (adversarial hash collision clustering)
 *   - rehash: O(Capacity) amortized O(1) per insertion
 * Auxiliary Space: O(Capacity) contiguous slot array (no per-node heap allocs).
 * Memory Contract: Manual new[] / delete[] with complete Rule of Five.
 * ============================================================================
 */

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace dsa {

template <typename K, typename Enable = void>
struct DefaultHash;

template <>
struct DefaultHash<std::string> {
    std::size_t operator()(const std::string& key) const noexcept {
        // 64-bit FNV-1a hash
        std::uint64_t hash = 14695981039346656037ULL;
        for (unsigned char ch : key) {
            hash ^= static_cast<std::uint64_t>(ch);
            hash *= 1099511628211ULL;
        }
        return static_cast<std::size_t>(hash);
    }
};

template <typename K>
struct DefaultHash<K, typename std::enable_if<std::is_integral<K>::value>::type> {
    std::size_t operator()(K key) const noexcept {
        // SplitMix64 mixing
        std::uint64_t x = static_cast<std::uint64_t>(key);
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        x = x ^ (x >> 31);
        return static_cast<std::size_t>(x);
    }
};

template <typename K, typename V, typename Hasher = DefaultHash<K>>
class HashTable {
public:
    static constexpr std::size_t kDefaultCapacity = 16;

    explicit HashTable(std::size_t initialCapacity = kDefaultCapacity, Hasher hasher = Hasher{})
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
        : slots_(nullptr),
          capacity_(other.capacity_),
          size_(other.size_),
          tombstones_(other.tombstones_),
          hasher_(other.hasher_) {
        if (capacity_ > 0) {
            slots_ = new Slot[capacity_];
            try {
                for (std::size_t i = 0; i < capacity_; ++i) {
                    slots_[i] = other.slots_[i];
                }
            } catch (...) {
                delete[] slots_;
                slots_ = nullptr;
                capacity_ = 0;
                size_ = 0;
                tombstones_ = 0;
                throw;
            }
        }
    }

    HashTable& operator=(const HashTable& other) {
        if (this == &other) {
            return *this;
        }
        HashTable copy(other);
        swap(copy);
        return *this;
    }

    HashTable(HashTable&& other) noexcept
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

    HashTable& operator=(HashTable&& other) noexcept {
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

    void swap(HashTable& other) noexcept {
        using std::swap;
        swap(slots_, other.slots_);
        swap(capacity_, other.capacity_);
        swap(size_, other.size_);
        swap(tombstones_, other.tombstones_);
        swap(hasher_, other.hasher_);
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
            slots_[probe.foundIndex].value.emplace(std::move(value));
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
        return &(*slots_[probe.foundIndex].value);
    }

    const V* find(const K& key) const {
        if (capacity_ == 0 || size_ == 0) {
            return nullptr;
        }
        const ProbeResult probe = probeKey(key);
        if (!probe.found) {
            return nullptr;
        }
        return &(*slots_[probe.foundIndex].value);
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
        target.key.reset();
        target.value.reset();
        target.state = SlotState::Deleted;
        --size_;
        ++tombstones_;
        return true;
    }

    void clear() noexcept {
        if (slots_ != nullptr) {
            for (std::size_t i = 0; i < capacity_; ++i) {
                if (slots_[i].state != SlotState::Empty) {
                    slots_[i].key.reset();
                    slots_[i].value.reset();
                    slots_[i].state = SlotState::Empty;
                }
            }
        }
        size_ = 0;
        tombstones_ = 0;
    }

    void reserve(std::size_t expectedElements) {
        // Ensure capacity keeps load factor below 0.70 without rehashing during bulk load.
        const std::size_t requiredCap = (expectedElements * 10 + 6) / 7 + 1;
        std::size_t targetCap = capacity_ == 0 ? kDefaultCapacity : capacity_;
        while (targetCap < requiredCap) {
            targetCap *= 2;
        }
        if (targetCap > capacity_) {
            rehash(targetCap);
        }
    }

    template <typename Fn>
    void forEach(Fn&& fn) const {
        if (slots_ == nullptr || size_ == 0) {
            return;
        }
        for (std::size_t i = 0; i < capacity_; ++i) {
            if (slots_[i].state == SlotState::Occupied) {
                fn(*slots_[i].key, *slots_[i].value);
            }
        }
    }

    std::size_t size() const noexcept {
        return size_;
    }

    std::size_t capacity() const noexcept {
        return capacity_;
    }

    std::size_t tombstoneCount() const noexcept {
        return tombstones_;
    }

    bool empty() const noexcept {
        return size_ == 0;
    }

    double loadFactor() const noexcept {
        if (capacity_ == 0) {
            return 0.0;
        }
        return static_cast<double>(size_) / static_cast<double>(capacity_);
    }

private:
    enum class SlotState : std::uint8_t {
        Empty,
        Occupied,
        Deleted
    };

    struct Slot {
        SlotState state = SlotState::Empty;
        std::optional<K> key;
        std::optional<V> value;
    };

    struct ProbeResult {
        bool found = false;
        std::size_t foundIndex = 0;
        std::size_t insertIndex = 0;
    };

    static std::size_t normalizeCapacity(std::size_t requested) {
        std::size_t cap = kDefaultCapacity;
        while (cap < requested) {
            if (cap > (static_cast<std::size_t>(-1) / 2)) {
                throw std::length_error("HashTable capacity overflow");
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

            if (slot.state == SlotState::Empty) {
                const std::size_t target = (firstTombstone < capacity_) ? firstTombstone : idx;
                return ProbeResult{false, 0, target};
            }
            if (slot.state == SlotState::Deleted) {
                if (firstTombstone == capacity_) {
                    firstTombstone = idx;
                }
            } else if (*slot.key == key) {
                return ProbeResult{true, idx, idx};
            }
        }

        if (firstTombstone < capacity_) {
            return ProbeResult{false, 0, firstTombstone};
        }
        throw std::runtime_error("HashTable probe exhausted all slots");
    }

    bool needsRehashForNewEntry() const noexcept {
        return (size_ + tombstones_ + 1) * 10 >= capacity_ * 7;
    }

    std::size_t nextCapacityForRehash() const {
        // Grow only when live occupancy is >= 50%; otherwise rehash in-place to clear Tombstones.
        if ((size_ + 1) * 2 >= capacity_) {
            if (capacity_ > (static_cast<std::size_t>(-1) / 2)) {
                throw std::length_error("HashTable capacity overflow");
            }
            return capacity_ * 2;
        }
        return capacity_;
    }

    void placeNewEntry(std::size_t idx, const K& key, V&& value) {
        Slot& target = slots_[idx];
        if (target.state == SlotState::Deleted) {
            --tombstones_;
        }
        target.key.emplace(key);
        target.value.emplace(std::move(value));
        target.state = SlotState::Occupied;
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
                    if (oldSlots[i].state == SlotState::Occupied) {
                        const ProbeResult probe = probeKey(*oldSlots[i].key);
                        Slot& dest = slots_[probe.insertIndex];
                        dest.key.emplace(std::move(*oldSlots[i].key));
                        dest.value.emplace(std::move(*oldSlots[i].value));
                        dest.state = SlotState::Occupied;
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
