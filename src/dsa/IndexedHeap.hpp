#ifndef DSA_INDEXED_HEAP_HPP
#define DSA_INDEXED_HEAP_HPP

#include <cassert>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>

namespace dsa {

// Custom from-scratch Indexed Priority Heap:
// Combines a binary heap (Entry* heap_) with an open-addressing linear-probing hash table
// (TableSlot* table_ mapping K -> heapIndex) using Tombstone deletion & smart rehashing.
//
// Solves Performance Conflict Pair 5.4:
// - O(log N) push & popTop (like a standard binary heap)
// - O(1) average contains / get
// - O(log N) average updatePriority & remove by arbitrary Key (impossible in std::priority_queue!)
//
// Complexity:
// - push(key, value): O(log N) expected (amortized O(1) hash insert + O(log N) siftUp).
// - update(key, value): O(log N) expected (O(1) hash lookup + siftUp/siftDown).
// - remove(key): O(log N) expected (O(1) hash lookup + O(log N) sift).
// - peekTop(): O(1).
// - popTopEntry(): O(log N) expected.
// - contains(key) / get(key): O(1) expected.
// - Space: O(N).
//
// Rule of Five: Manages raw dynamic arrays heap_ and table_ via new[] / delete[].
template <typename K,
          typename V,
          typename HigherPriorityComp = std::greater<V>,
          typename Hash = std::hash<K>>
class IndexedHeap {
public:
    struct Entry {
        K key{};
        V value{};
    };

    static constexpr std::size_t kMinHeapCapacity = 8;
    static constexpr std::size_t kMinTableCapacity = 16;

    explicit IndexedHeap(std::size_t initialCapacity = kMinHeapCapacity,
                         HigherPriorityComp comp = HigherPriorityComp(),
                         Hash hasher = Hash())
        : higher_(std::move(comp)),
          hasher_(std::move(hasher)),
          heapCap_(normalizeHeapCap(initialCapacity)),
          heapSize_(0),
          heap_(new Entry[heapCap_]),
          tableCap_(normalizeTableCap(heapCap_ * 2)),
          occupiedCount_(0),
          tombstoneCount_(0),
          table_(new TableSlot[tableCap_]) {
        assert(keepsPromise());
    }

    ~IndexedHeap() {
        delete[] heap_;
        delete[] table_;
        heap_ = nullptr;
        table_ = nullptr;
        heapSize_ = 0;
        heapCap_ = 0;
        tableCap_ = 0;
        occupiedCount_ = 0;
        tombstoneCount_ = 0;
    }

    IndexedHeap(const IndexedHeap& other)
        : higher_(other.higher_),
          hasher_(other.hasher_),
          heapCap_(other.heapCap_),
          heapSize_(other.heapSize_),
          heap_(new Entry[other.heapCap_]),
          tableCap_(other.tableCap_),
          occupiedCount_(other.occupiedCount_),
          tombstoneCount_(other.tombstoneCount_),
          table_(new TableSlot[other.tableCap_]) {
        try {
            for (std::size_t i = 0; i < heapSize_; ++i) {
                heap_[i] = other.heap_[i];
            }
            for (std::size_t i = 0; i < tableCap_; ++i) {
                table_[i] = other.table_[i];
            }
        } catch (...) {
            delete[] heap_;
            delete[] table_;
            throw;
        }
        assert(keepsPromise());
    }

    IndexedHeap& operator=(const IndexedHeap& other) {
        if (this == &other) {
            return *this;
        }
        IndexedHeap copy(other);
        swap(copy);
        assert(keepsPromise());
        return *this;
    }

    IndexedHeap(IndexedHeap&& other) noexcept
        : higher_(std::move(other.higher_)),
          hasher_(std::move(other.hasher_)),
          heapCap_(other.heapCap_),
          heapSize_(other.heapSize_),
          heap_(other.heap_),
          tableCap_(other.tableCap_),
          occupiedCount_(other.occupiedCount_),
          tombstoneCount_(other.tombstoneCount_),
          table_(other.table_) {
        other.heapCap_ = kMinHeapCapacity;
        other.heapSize_ = 0;
        other.heap_ = new Entry[kMinHeapCapacity];
        other.tableCap_ = kMinTableCapacity;
        other.occupiedCount_ = 0;
        other.tombstoneCount_ = 0;
        other.table_ = new TableSlot[kMinTableCapacity];
        assert(keepsPromise());
        assert(other.keepsPromise());
    }

    IndexedHeap& operator=(IndexedHeap&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] heap_;
        delete[] table_;

        higher_ = std::move(other.higher_);
        hasher_ = std::move(other.hasher_);
        heapCap_ = other.heapCap_;
        heapSize_ = other.heapSize_;
        heap_ = other.heap_;
        tableCap_ = other.tableCap_;
        occupiedCount_ = other.occupiedCount_;
        tombstoneCount_ = other.tombstoneCount_;
        table_ = other.table_;

        other.heapCap_ = kMinHeapCapacity;
        other.heapSize_ = 0;
        other.heap_ = new Entry[kMinHeapCapacity];
        other.tableCap_ = kMinTableCapacity;
        other.occupiedCount_ = 0;
        other.tombstoneCount_ = 0;
        other.table_ = new TableSlot[kMinTableCapacity];

        assert(keepsPromise());
        assert(other.keepsPromise());
        return *this;
    }

    void swap(IndexedHeap& other) noexcept {
        std::swap(higher_, other.higher_);
        std::swap(hasher_, other.hasher_);
        std::swap(heapCap_, other.heapCap_);
        std::swap(heapSize_, other.heapSize_);
        std::swap(heap_, other.heap_);
        std::swap(tableCap_, other.tableCap_);
        std::swap(occupiedCount_, other.occupiedCount_);
        std::swap(tombstoneCount_, other.tombstoneCount_);
        std::swap(table_, other.table_);
    }

    bool keepsPromise() const noexcept {
        return heap_ != nullptr &&
               table_ != nullptr &&
               heapCap_ >= kMinHeapCapacity &&
               tableCap_ >= kMinTableCapacity &&
               (tableCap_ & (tableCap_ - 1)) == 0 &&
               heapSize_ <= heapCap_ &&
               occupiedCount_ == heapSize_ &&
               (occupiedCount_ + tombstoneCount_) <= tableCap_;
    }

    void push(const K& key, const V& value) {
        if (contains(key)) {
            throw std::invalid_argument("IndexedHeap: duplicate key");
        }
        ensureCapacityForInsert();

        const std::size_t idx = heapSize_;
        heap_[idx].key = key;
        heap_[idx].value = value;
        ++heapSize_;

        insertNewTableMapping(key, idx);
        siftUp(idx);
        assert(keepsPromise());
    }

    void update(const K& key, const V& newValue) {
        const std::size_t slot = findOccupiedSlot(key);
        if (slot == kNpos) {
            throw std::out_of_range("IndexedHeap::update: key not found");
        }
        const std::size_t idx = table_[slot].heapIndex;
        const bool isNowHigher = higher_(newValue, heap_[idx].value);
        heap_[idx].value = newValue;
        if (isNowHigher) {
            siftUp(idx);
        } else {
            siftDown(idx);
        }
        assert(keepsPromise());
    }

    void remove(const K& key) {
        const std::size_t slot = findOccupiedSlot(key);
        if (slot == kNpos) {
            throw std::out_of_range("IndexedHeap::remove: key not found");
        }
        const std::size_t idx = table_[slot].heapIndex;

        table_[slot].state = SlotState::Tombstone;
        table_[slot].key = K{};
        table_[slot].heapIndex = 0;
        --occupiedCount_;
        ++tombstoneCount_;

        const std::size_t last = heapSize_ - 1;
        if (idx != last) {
            heap_[idx] = std::move(heap_[last]);
            heap_[last] = Entry{};
            const std::size_t movedSlot = findOccupiedSlot(heap_[idx].key);
            if (movedSlot == kNpos) {
                throw std::logic_error("IndexedHeap::remove: hash table desynced");
            }
            table_[movedSlot].heapIndex = idx;
            --heapSize_;
            if (!siftUp(idx)) {
                siftDown(idx);
            }
        } else {
            heap_[last] = Entry{};
            --heapSize_;
        }
        assert(keepsPromise());
    }

    bool contains(const K& key) const {
        return findOccupiedSlot(key) != kNpos;
    }

    const V& get(const K& key) const {
        const std::size_t slot = findOccupiedSlot(key);
        if (slot == kNpos) {
            throw std::out_of_range("IndexedHeap::get: key not found");
        }
        return heap_[table_[slot].heapIndex].value;
    }

    const Entry& peekTop() const {
        if (heapSize_ == 0) {
            throw std::out_of_range("IndexedHeap::peekTop: heap is empty");
        }
        return heap_[0];
    }

    Entry popTopEntry() {
        if (heapSize_ == 0) {
            throw std::out_of_range("IndexedHeap::popTopEntry: heap is empty");
        }
        // Lookup slot BEFORE moving heap_[0] so heap_[0].key is not moved-from yet.
        const std::size_t topSlot = findOccupiedSlot(heap_[0].key);
        if (topSlot == kNpos) {
            throw std::logic_error("IndexedHeap::popTopEntry: root missing from hash table");
        }

        Entry top = std::move(heap_[0]);
        table_[topSlot].state = SlotState::Tombstone;
        table_[topSlot].key = K{};
        table_[topSlot].heapIndex = 0;
        --occupiedCount_;
        ++tombstoneCount_;

        const std::size_t last = heapSize_ - 1;
        if (last > 0) {
            heap_[0] = std::move(heap_[last]);
            heap_[last] = Entry{};
            const std::size_t movedSlot = findOccupiedSlot(heap_[0].key);
            if (movedSlot == kNpos) {
                throw std::logic_error("IndexedHeap::popTopEntry: moved element missing from hash table");
            }
            table_[movedSlot].heapIndex = 0;
            --heapSize_;
            siftDown(0);
        } else {
            heap_[0] = Entry{};
            --heapSize_;
        }

        assert(keepsPromise());
        return top;
    }

    void clear() {
        for (std::size_t i = 0; i < heapSize_; ++i) {
            heap_[i] = Entry{};
        }
        for (std::size_t i = 0; i < tableCap_; ++i) {
            table_[i].state = SlotState::Empty;
            table_[i].key = K{};
            table_[i].heapIndex = 0;
        }
        heapSize_ = 0;
        occupiedCount_ = 0;
        tombstoneCount_ = 0;
        assert(keepsPromise());
    }

    // Exhaustive O(N) structural verification for debug tests and stress harnesses.
    void verifyIntegrity() const {
        if (!keepsPromise()) {
            throw std::logic_error("IndexedHeap::verifyIntegrity: basic promise failed");
        }
        std::size_t countedOccupied = 0;
        std::size_t countedTombstones = 0;
        for (std::size_t s = 0; s < tableCap_; ++s) {
            if (table_[s].state == SlotState::Occupied) {
                ++countedOccupied;
                const std::size_t idx = table_[s].heapIndex;
                if (idx >= heapSize_ || heap_[idx].key != table_[s].key) {
                    throw std::logic_error("IndexedHeap::verifyIntegrity: table->heap mismatch");
                }
            } else if (table_[s].state == SlotState::Tombstone) {
                ++countedTombstones;
            }
        }
        if (countedOccupied != heapSize_ || countedTombstones != tombstoneCount_) {
            throw std::logic_error("IndexedHeap::verifyIntegrity: table slot counts mismatch");
        }
        for (std::size_t i = 0; i < heapSize_; ++i) {
            const std::size_t slot = findOccupiedSlot(heap_[i].key);
            if (slot == kNpos || table_[slot].heapIndex != i) {
                throw std::logic_error("IndexedHeap::verifyIntegrity: heap->table bijection broken");
            }
            if (i > 0) {
                const std::size_t parent = (i - 1) / 2;
                if (higher_(heap_[i].value, heap_[parent].value)) {
                    throw std::logic_error("IndexedHeap::verifyIntegrity: heap order violated");
                }
            }
        }
    }

    std::size_t size() const noexcept { return heapSize_; }
    bool empty() const noexcept { return heapSize_ == 0; }
    std::size_t heapCapacity() const noexcept { return heapCap_; }
    std::size_t tableCapacity() const noexcept { return tableCap_; }
    std::size_t tombstoneCount() const noexcept { return tombstoneCount_; }

private:
    enum class SlotState : unsigned char {
        Empty = 0,
        Occupied = 1,
        Tombstone = 2
    };

    struct TableSlot {
        SlotState state = SlotState::Empty;
        K key{};
        std::size_t heapIndex = 0;
    };

    static constexpr std::size_t kNpos = (std::numeric_limits<std::size_t>::max)();

    static std::size_t normalizeHeapCap(std::size_t cap) {
        return cap < kMinHeapCapacity ? kMinHeapCapacity : cap;
    }

    static std::size_t normalizeTableCap(std::size_t minCap) {
        std::size_t cap = kMinTableCapacity;
        while (cap < minCap) {
            cap *= 2;
        }
        return cap;
    }

    std::size_t findOccupiedSlot(const K& key) const {
        const std::size_t mask = tableCap_ - 1;
        const std::size_t base = hasher_(key) & mask;
        for (std::size_t step = 0; step < tableCap_; ++step) {
            const std::size_t slot = (base + step) & mask;
            if (table_[slot].state == SlotState::Empty) {
                return kNpos;
            }
            if (table_[slot].state == SlotState::Occupied && table_[slot].key == key) {
                return slot;
            }
        }
        return kNpos;
    }

    void ensureCapacityForInsert() {
        if (heapSize_ == heapCap_) {
            const std::size_t nextHeapCap = heapCap_ * 2;
            Entry* nextHeap = new Entry[nextHeapCap];
            for (std::size_t i = 0; i < heapSize_; ++i) {
                nextHeap[i] = std::move(heap_[i]);
            }
            delete[] heap_;
            heap_ = nextHeap;
            heapCap_ = nextHeapCap;
        }

        // Rehash when occupied + tombstones reach >= 70% load factor.
        if ((occupiedCount_ + tombstoneCount_ + 1) * 10 >= tableCap_ * 7) {
            // Only grow when active occupancy is >= 50%; otherwise reclaim tombstones in-place.
            const std::size_t nextTableCap = (occupiedCount_ * 2 >= tableCap_) ? (tableCap_ * 2) : tableCap_;
            rehashTable(nextTableCap);
        }
    }

    void rehashTable(std::size_t nextTableCap) {
        TableSlot* nextTable = new TableSlot[nextTableCap];
        const std::size_t mask = nextTableCap - 1;
        for (std::size_t i = 0; i < heapSize_; ++i) {
            const std::size_t base = hasher_(heap_[i].key) & mask;
            std::size_t slot = base;
            while (nextTable[slot].state == SlotState::Occupied) {
                slot = (slot + 1) & mask;
            }
            nextTable[slot].state = SlotState::Occupied;
            nextTable[slot].key = heap_[i].key;
            nextTable[slot].heapIndex = i;
        }
        delete[] table_;
        table_ = nextTable;
        tableCap_ = nextTableCap;
        tombstoneCount_ = 0;
        occupiedCount_ = heapSize_;
    }

    void insertNewTableMapping(const K& key, std::size_t heapIndex) {
        const std::size_t mask = tableCap_ - 1;
        const std::size_t base = hasher_(key) & mask;
        std::size_t firstTombstone = kNpos;
        for (std::size_t step = 0; step < tableCap_; ++step) {
            const std::size_t slot = (base + step) & mask;
            if (table_[slot].state == SlotState::Empty) {
                const std::size_t target = (firstTombstone != kNpos) ? firstTombstone : slot;
                if (table_[target].state == SlotState::Tombstone) {
                    --tombstoneCount_;
                }
                table_[target].state = SlotState::Occupied;
                table_[target].key = key;
                table_[target].heapIndex = heapIndex;
                ++occupiedCount_;
                return;
            }
            if (table_[slot].state == SlotState::Tombstone && firstTombstone == kNpos) {
                firstTombstone = slot;
            }
        }
        if (firstTombstone != kNpos) {
            --tombstoneCount_;
            table_[firstTombstone].state = SlotState::Occupied;
            table_[firstTombstone].key = key;
            table_[firstTombstone].heapIndex = heapIndex;
            ++occupiedCount_;
            return;
        }
        throw std::logic_error("IndexedHeap::insertNewTableMapping: hash table full");
    }

    void swapNodes(std::size_t i, std::size_t j) {
        if (i == j) {
            return;
        }
        const std::size_t slotI = findOccupiedSlot(heap_[i].key);
        const std::size_t slotJ = findOccupiedSlot(heap_[j].key);
        if (slotI == kNpos || slotJ == kNpos) {
            throw std::logic_error("IndexedHeap::swapNodes: hash table desynced");
        }
        std::swap(heap_[i], heap_[j]);
        table_[slotI].heapIndex = j;
        table_[slotJ].heapIndex = i;
    }

    bool siftUp(std::size_t idx) {
        bool moved = false;
        while (idx > 0) {
            const std::size_t parent = (idx - 1) / 2;
            if (higher_(heap_[idx].value, heap_[parent].value)) {
                swapNodes(idx, parent);
                idx = parent;
                moved = true;
            } else {
                break;
            }
        }
        return moved;
    }

    void siftDown(std::size_t idx) {
        while (true) {
            const std::size_t left = idx * 2 + 1;
            const std::size_t right = left + 1;
            std::size_t best = idx;
            if (left < heapSize_ && higher_(heap_[left].value, heap_[best].value)) {
                best = left;
            }
            if (right < heapSize_ && higher_(heap_[right].value, heap_[best].value)) {
                best = right;
            }
            if (best == idx) {
                break;
            }
            swapNodes(idx, best);
            idx = best;
        }
    }

    HigherPriorityComp higher_;
    Hash hasher_;
    std::size_t heapCap_;
    std::size_t heapSize_;
    Entry* heap_;
    std::size_t tableCap_;
    std::size_t occupiedCount_;
    std::size_t tombstoneCount_;
    TableSlot* table_;
};

}  // namespace dsa

#endif  // DSA_INDEXED_HEAP_HPP
