#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "dsa/CircularBuffer.hpp"

namespace {

int gPassed = 0;
int gFailed = 0;

void check(bool ok, const char* expr, int line) {
    if (ok) {
        ++gPassed;
    } else {
        ++gFailed;
        std::cerr << "[FAIL] Line " << line << ": " << expr << "\n";
    }
}

#define ASSERT_TRUE(expr) check((expr), #expr, __LINE__)
#define ASSERT_EQ(a, b) check((a) == (b), #a " == " #b, __LINE__)
#define ASSERT_THROWS(stmt, ExType) \
    do { \
        bool caught = false; \
        try { stmt; } catch (const ExType&) { caught = true; } \
        check(caught, #stmt " throws " #ExType, __LINE__); \
    } while (false)

using dsa::CircularBuffer;

// Non-trivial tracked record used to prove deep-copy independence and zero leaks under Ro5.
struct StockMovement {
    std::int64_t timestamp = 0;
    std::string sku;
    int deltaQty = 0;

    static int liveInstances;

    StockMovement() { ++liveInstances; }
    StockMovement(std::int64_t ts, std::string s, int delta)
        : timestamp(ts), sku(std::move(s)), deltaQty(delta) {
        ++liveInstances;
    }
    StockMovement(const StockMovement& other)
        : timestamp(other.timestamp), sku(other.sku), deltaQty(other.deltaQty) {
        ++liveInstances;
    }
    StockMovement(StockMovement&& other) noexcept
        : timestamp(other.timestamp), sku(std::move(other.sku)), deltaQty(other.deltaQty) {
        ++liveInstances;
    }
    StockMovement& operator=(const StockMovement&) = default;
    StockMovement& operator=(StockMovement&&) noexcept = default;
    ~StockMovement() { --liveInstances; }
};

int StockMovement::liveInstances = 0;

bool operator==(const StockMovement& a, const StockMovement& b) {
    return a.timestamp == b.timestamp && a.sku == b.sku && a.deltaQty == b.deltaQty;
}

// 1. Construction boundaries & empty-buffer edge cases
void testConstructionAndEmptyEdgeCases() {
    ASSERT_THROWS(CircularBuffer<int>(0), std::invalid_argument);

    CircularBuffer<int> emptyBuf(4);
    ASSERT_TRUE(emptyBuf.keepsPromise());
    ASSERT_TRUE(emptyBuf.empty());
    ASSERT_TRUE(!emptyBuf.full());
    ASSERT_EQ(emptyBuf.size(), 0u);
    ASSERT_EQ(emptyBuf.capacity(), 4u);
    ASSERT_EQ(emptyBuf.totalPushed(), 0u);
    ASSERT_EQ(emptyBuf.overwrittenCount(), 0u);

    ASSERT_THROWS(emptyBuf.oldest(), std::underflow_error);
    ASSERT_THROWS(emptyBuf.latest(), std::underflow_error);
    ASSERT_THROWS(emptyBuf.popOldest(), std::underflow_error);
    ASSERT_THROWS(emptyBuf.at(0), std::out_of_range);
    ASSERT_EQ(emptyBuf.snapshotOldestToNewest().size(), 0u);
    ASSERT_EQ(emptyBuf.snapshotNewestToOldest().size(), 0u);

    // Capacity == 1 boundary: every push after the first overwrites immediately
    CircularBuffer<int> single(1);
    ASSERT_TRUE(!single.pushOverwrite(10));
    ASSERT_TRUE(single.full());
    ASSERT_EQ(single.oldest(), 10);
    ASSERT_EQ(single.latest(), 10);

    ASSERT_TRUE(single.pushOverwrite(20));
    ASSERT_EQ(single.size(), 1u);
    ASSERT_EQ(single.overwrittenCount(), 1u);
    ASSERT_EQ(single.oldest(), 20);
    ASSERT_EQ(single.latest(), 20);
    ASSERT_EQ(single.popOldest(), 20);
    ASSERT_TRUE(single.empty());
}

// 2. FIFO wrap-around, overwrite oldest, random logical access, pop, and clear
void testFifoWrapAroundAndOverwrite() {
    CircularBuffer<int> buf(3);

    ASSERT_TRUE(!buf.pushOverwrite(100));
    ASSERT_TRUE(!buf.pushOverwrite(200));
    ASSERT_TRUE(!buf.pushOverwrite(300));
    ASSERT_TRUE(buf.full());
    ASSERT_EQ(buf.oldest(), 100);
    ASSERT_EQ(buf.latest(), 300);
    ASSERT_EQ(buf.overwrittenCount(), 0u);

    // Overwrite oldest (100 -> evicted)
    ASSERT_TRUE(buf.pushOverwrite(400));
    ASSERT_EQ(buf.size(), 3u);
    ASSERT_EQ(buf.overwrittenCount(), 1u);
    ASSERT_EQ(buf.oldest(), 200);
    ASSERT_EQ(buf.latest(), 400);
    ASSERT_EQ(buf.at(0), 200);
    ASSERT_EQ(buf.at(1), 300);
    ASSERT_EQ(buf.at(2), 400);
    ASSERT_THROWS(buf.at(3), std::out_of_range);

    // Push again -> 200 evicted; buffer holds [300, 400, 500]
    ASSERT_TRUE(buf.pushOverwrite(500));
    const std::vector<int> asc = buf.snapshotOldestToNewest();
    const std::vector<int> desc = buf.snapshotNewestToOldest();
    ASSERT_EQ(asc.size(), 3u);
    ASSERT_EQ(asc[0], 300);
    ASSERT_EQ(asc[1], 400);
    ASSERT_EQ(asc[2], 500);
    ASSERT_EQ(desc[0], 500);
    ASSERT_EQ(desc[1], 400);
    ASSERT_EQ(desc[2], 300);

    // Pop oldest (300), then push (600) without overwrite
    ASSERT_EQ(buf.popOldest(), 300);
    ASSERT_EQ(buf.size(), 2u);
    ASSERT_TRUE(!buf.full());
    ASSERT_TRUE(!buf.pushOverwrite(600));
    ASSERT_TRUE(buf.full());
    ASSERT_EQ(buf.oldest(), 400);
    ASSERT_EQ(buf.latest(), 600);

    buf.clear();
    ASSERT_TRUE(buf.empty());
    ASSERT_EQ(buf.size(), 0u);
    ASSERT_EQ(buf.capacity(), 3u);
    ASSERT_TRUE(buf.keepsPromise());
}

// 3. Complete Rule of Five lifecycle verification (deep copy, self-assign, move, leak tracking)
void testRuleOfFiveLifecycle() {
    ASSERT_EQ(StockMovement::liveInstances, 0);
    {
        CircularBuffer<StockMovement> original(3);
        original.pushOverwrite(StockMovement(1001, "LAP-01", +10));
        original.pushOverwrite(StockMovement(1002, "MOU-02", -2));
        original.pushOverwrite(StockMovement(1003, "KEY-03", +5));
        original.pushOverwrite(StockMovement(1004, "SSD-04", -1));  // wraps head_ to index 1

        // Copy Constructor: independent heap buffer
        CircularBuffer<StockMovement> copied(original);
        ASSERT_TRUE(copied.keepsPromise());
        ASSERT_EQ(copied.size(), 3u);
        ASSERT_EQ(copied.capacity(), 3u);
        ASSERT_EQ(copied.oldest().sku, std::string("MOU-02"));
        ASSERT_EQ(copied.latest().sku, std::string("SSD-04"));

        // Mutating copy must NOT affect original
        copied.pushOverwrite(StockMovement(1005, "RAM-05", +8));
        ASSERT_EQ(original.oldest().sku, std::string("MOU-02"));
        ASSERT_EQ(original.latest().sku, std::string("SSD-04"));
        ASSERT_EQ(copied.oldest().sku, std::string("KEY-03"));
        ASSERT_EQ(copied.latest().sku, std::string("RAM-05"));

        // Copy Assignment (overwrite smaller buffer) + self-assignment guard
        CircularBuffer<StockMovement> assigned(2);
        assigned.pushOverwrite(StockMovement(9000, "OLD-99", -9));
        assigned = original;
        ASSERT_TRUE(assigned.keepsPromise());
        ASSERT_EQ(assigned.capacity(), 3u);
        ASSERT_EQ(assigned.size(), 3u);
        ASSERT_EQ(assigned.at(0).sku, std::string("MOU-02"));
        ASSERT_EQ(assigned.at(2).sku, std::string("SSD-04"));
        ASSERT_EQ(assigned.oldest(), original.oldest());
        ASSERT_EQ(assigned.latest(), original.latest());

        CircularBuffer<StockMovement>* selfPtr = &assigned;
        assigned = *selfPtr;
        ASSERT_TRUE(assigned.keepsPromise());
        ASSERT_EQ(assigned.size(), 3u);
        ASSERT_EQ(assigned.latest().sku, std::string("SSD-04"));

        // Move Constructor: O(1) transfer, source enters valid empty moved-from state
        CircularBuffer<StockMovement> moved(std::move(copied));
        ASSERT_TRUE(moved.keepsPromise());
        ASSERT_TRUE(copied.keepsPromise());
        ASSERT_EQ(copied.size(), 0u);
        ASSERT_EQ(copied.capacity(), 0u);
        ASSERT_THROWS(copied.pushOverwrite(StockMovement(1006, "BAD", 1)), std::logic_error);
        ASSERT_EQ(moved.size(), 3u);
        ASSERT_EQ(moved.latest().sku, std::string("RAM-05"));

        // Move Assignment + self-move guard + reviving moved-from via copy-assign
        CircularBuffer<StockMovement> moveTarget(5);
        moveTarget.pushOverwrite(StockMovement(777, "TMP-01", 1));
        moveTarget = std::move(moved);
        ASSERT_TRUE(moveTarget.keepsPromise());
        ASSERT_TRUE(moved.keepsPromise());
        ASSERT_EQ(moveTarget.capacity(), 3u);
        ASSERT_EQ(moveTarget.latest().sku, std::string("RAM-05"));
        ASSERT_EQ(moved.capacity(), 0u);

        // Self-move assignment must remain safe
        CircularBuffer<StockMovement>* moveSelfPtr = &moveTarget;
        moveTarget = std::move(*moveSelfPtr);
        ASSERT_TRUE(moveTarget.keepsPromise());
        ASSERT_EQ(moveTarget.size(), 3u);

        // Reviving moved-from object via copy assignment
        copied = original;
        ASSERT_TRUE(copied.keepsPromise());
        ASSERT_EQ(copied.capacity(), 3u);
        ASSERT_EQ(copied.oldest().sku, std::string("MOU-02"));
    }
    // Every heap-allocated StockMovement slot must be destroyed cleanly!
    ASSERT_EQ(StockMovement::liveInstances, 0);
}

// 4. Stress test: 10,000 continuous stock movements into K=100 ring buffer
void testStress10000Events() {
    constexpr std::size_t kWindow = 100;
    constexpr std::size_t kTotalEvents = 10000;
    CircularBuffer<int> ring(kWindow);

    for (std::size_t i = 0; i < kTotalEvents; ++i) {
        const bool overwritten = ring.pushOverwrite(static_cast<int>(i));
        if (i < kWindow) {
            ASSERT_TRUE(!overwritten);
        } else {
            ASSERT_TRUE(overwritten);
        }
    }

    ASSERT_EQ(ring.size(), kWindow);
    ASSERT_EQ(ring.totalPushed(), kTotalEvents);
    ASSERT_EQ(ring.overwrittenCount(), kTotalEvents - kWindow);
    ASSERT_EQ(ring.oldest(), static_cast<int>(kTotalEvents - kWindow));
    ASSERT_EQ(ring.latest(), static_cast<int>(kTotalEvents - 1));

    const std::vector<int> snap = ring.snapshotOldestToNewest();
    ASSERT_EQ(snap.size(), kWindow);
    for (std::size_t i = 0; i < kWindow; ++i) {
        ASSERT_EQ(snap[i], static_cast<int>(kTotalEvents - kWindow + i));
    }
}

}  // namespace

int main() {
    testConstructionAndEmptyEdgeCases();
    testFifoWrapAroundAndOverwrite();
    testRuleOfFiveLifecycle();
    testStress10000Events();

    std::cout << "[Dat DSA CircularBuffer Ro5 Tests] Passed: " << gPassed
              << ", Failed: " << gFailed << "\n";
    return gFailed == 0 ? 0 : 1;
}
