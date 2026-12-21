#include <algorithm>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "dsa/BinarySearchRange.hpp"
#include "dsa/MergeSort.hpp"
#include "dsa/PrefixSum.hpp"
#include "dsa/adapters/SortedRangeAdapters.hpp"

namespace {

int gPassed = 0;
int gFailed = 0;

void check(bool condition, const char* expr, int line) {
    if (condition) {
        ++gPassed;
    } else {
        ++gFailed;
        std::cerr << "[FAIL] Line " << line << ": " << expr << "\n";
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

template <typename Fn>
void checkThrows(Fn&& fn, const char* desc, int line) {
    try {
        fn();
        ++gFailed;
        std::cerr << "[FAIL] Line " << line << ": Expected exception for " << desc << "\n";
    } catch (const std::exception&) {
        ++gPassed;
    }
}

struct TaggedValue {
    int key;
    int originIdx;
};

void testMergeSortBasicAndStability() {
    // Empty and single-element arrays
    std::vector<int> emptyVec;
    dsa::mergeSort(emptyVec);
    CHECK(emptyVec.empty());

    std::vector<int> single = {42};
    dsa::mergeSort(single);
    CHECK(single.size() == 1 && single[0] == 42);

    // Already sorted, reverse sorted, and all equal
    std::vector<int> sorted = {1, 2, 3, 4, 5};
    dsa::mergeSort(sorted);
    for (std::size_t i = 1; i < sorted.size(); ++i) {
        CHECK(sorted[i - 1] <= sorted[i]);
    }

    std::vector<int> reversed = {9, 7, 5, 3, 1, -2};
    dsa::mergeSort(reversed);
    CHECK(reversed.front() == -2 && reversed.back() == 9);
    for (std::size_t i = 1; i < reversed.size(); ++i) {
        CHECK(reversed[i - 1] <= reversed[i]);
    }

    std::vector<int> allEqual(20, 7);
    dsa::mergeSort(allEqual);
    CHECK(allEqual.size() == 20 && allEqual[0] == 7 && allEqual[19] == 7);

    // Strict stability check: equal keys must preserve original relative order.
    std::vector<TaggedValue> tagged = {
        {3, 0}, {1, 1}, {2, 2}, {3, 3}, {1, 4}, {2, 5}, {3, 6}, {1, 7}, {0, 8}, {2, 9}
    };
    dsa::mergeSort(tagged, [](const TaggedValue& a, const TaggedValue& b) {
        return a.key < b.key;
    });
    for (std::size_t i = 1; i < tagged.size(); ++i) {
        CHECK(tagged[i - 1].key <= tagged[i].key);
        if (tagged[i - 1].key == tagged[i].key) {
            CHECK(tagged[i - 1].originIdx < tagged[i].originIdx);
        }
    }

    // Randomized N = 5000 test
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(-500, 500);
    std::vector<TaggedValue> large;
    large.reserve(5000);
    for (int i = 0; i < 5000; ++i) {
        large.push_back({dist(rng), i});
    }
    dsa::mergeSort(large, [](const TaggedValue& a, const TaggedValue& b) {
        return a.key < b.key;
    });
    bool okOrderAndStable = true;
    for (std::size_t i = 1; i < large.size(); ++i) {
        if (large[i - 1].key > large[i].key) {
            okOrderAndStable = false;
            break;
        }
        if (large[i - 1].key == large[i].key && large[i - 1].originIdx >= large[i].originIdx) {
            okOrderAndStable = false;
            break;
        }
    }
    CHECK(okOrderAndStable);
}

void testBinarySearchRange() {
    std::vector<int> emptyVec;
    CHECK(dsa::findClosedRange(emptyVec.data(), emptyVec.size(), 1, 10).empty());
    CHECK(dsa::countInClosedRange(emptyVec, 1, 10) == 0);

    std::vector<int> data = {1, 2, 2, 2, 5, 8, 8, 10, 15};
    // min > max
    CHECK(dsa::queryClosedRange(data, 10, 5).empty());
    // Out of bounds left / right
    CHECK(dsa::queryClosedRange(data, -10, 0).empty());
    CHECK(dsa::queryClosedRange(data, 16, 100).empty());
    // Exact duplicate boundaries
    auto dupRange = dsa::queryClosedRange(data, 2, 8);
    CHECK(dupRange.size() == 6);  // 2, 2, 2, 5, 8, 8
    CHECK(dupRange.front() == 2 && dupRange.back() == 8);
    // Single-point closed range [2, 2]
    CHECK(dsa::countInClosedRange(data, 2, 2) == 3);
    // Entire array
    CHECK(dsa::countInClosedRange(data, 1, 15) == data.size());

    // Randomized equivalence against naive linear scan
    std::mt19937 rng(123);
    std::uniform_int_distribution<int> valDist(0, 50);
    std::vector<int> nums(500);
    for (int& v : nums) {
        v = valDist(rng);
    }
    dsa::mergeSort(nums);
    bool allMatch = true;
    for (int q = 0; q < 200; ++q) {
        const int a = valDist(rng);
        const int b = valDist(rng);
        std::size_t naiveCount = 0;
        for (int v : nums) {
            if (a <= b && v >= a && v <= b) {
                ++naiveCount;
            }
        }
        if (dsa::countInClosedRange(nums, a, b) != naiveCount) {
            allMatch = false;
            break;
        }
    }
    CHECK(allMatch);
}

void testPrefixSumRuleOfFiveAndQueries() {
    dsa::PrefixSum emptyPs;
    CHECK(emptyPs.empty());
    CHECK(emptyPs.keepsPromise());
    CHECK(emptyPs.verifyIntegrity());
    CHECK(emptyPs.totalSum() == 0);
    CHECK(emptyPs.queryKeyRange(0, 1000) == 0);
    checkThrows([&] { (void)emptyPs.queryIndexRange(0, 0); }, "queryIndexRange on empty", __LINE__);

    // Unsorted input with duplicate timestamps
    std::vector<dsa::RevenueBucket> raw = {
        {30, 500}, {10, 100}, {20, 200}, {10, 50}, {30, 100}, {50, 400}
    };
    dsa::PrefixSum ps;
    ps.buildFromUnsorted(raw);
    CHECK(ps.size() == 4);  // keys: 10(150), 20(200), 30(600), 50(400)
    CHECK(ps.verifyIntegrity());
    CHECK(ps.totalSum() == 1350);
    CHECK(ps.keyAt(0) == 10 && ps.valueAt(0) == 150);
    CHECK(ps.queryIndexRange(0, 0) == 150);
    CHECK(ps.queryIndexRange(1, 2) == 800);
    CHECK(ps.queryIndexRange(0, 3) == 1350);
    CHECK(ps.queryKeyRange(10, 30) == 950);
    CHECK(ps.queryKeyRange(15, 45) == 800);
    CHECK(ps.queryKeyRange(30, 10) == 0);
    CHECK(ps.queryKeyRange(60, 100) == 0);
    CHECK(ps.queryKeyRange(0, 5) == 0);
    checkThrows([&] { (void)ps.queryIndexRange(2, 1); }, "leftIdx > rightIdx", __LINE__);
    checkThrows([&] { (void)ps.queryIndexRange(0, 4); }, "rightIdx out of bounds", __LINE__);

    // Copy constructor independence
    dsa::PrefixSum copied(ps);
    CHECK(copied.verifyIntegrity());
    CHECK(copied.totalSum() == 1350);
    ps.buildFromUnsorted({{1, 999}});
    CHECK(ps.totalSum() == 999);
    CHECK(copied.totalSum() == 1350);
    CHECK(copied.size() == 4);

    // Copy assignment + self-assignment guard
    dsa::PrefixSum assigned;
    assigned = copied;
    CHECK(assigned.verifyIntegrity() && assigned.totalSum() == 1350);
    const dsa::PrefixSum& selfRef = assigned;
    assigned = selfRef;
    CHECK(assigned.verifyIntegrity() && assigned.totalSum() == 1350);

    // Move constructor + moved-from reuse
    dsa::PrefixSum movedCtor(std::move(copied));
    CHECK(movedCtor.verifyIntegrity() && movedCtor.totalSum() == 1350);
    CHECK(copied.keepsPromise() && copied.empty());
    copied.buildFromUnsorted({{5, 25}, {7, 75}});
    CHECK(copied.verifyIntegrity() && copied.totalSum() == 100);

    // Move assignment + self-move guard
    dsa::PrefixSum movedAssign;
    movedAssign = std::move(movedCtor);
    CHECK(movedAssign.verifyIntegrity() && movedAssign.totalSum() == 1350);
    CHECK(movedCtor.keepsPromise() && movedCtor.empty());
    dsa::PrefixSum& selfMoveRef = movedAssign;
    movedAssign = std::move(selfMoveRef);
    CHECK(movedAssign.verifyIntegrity() && movedAssign.totalSum() == 1350);

    // Clear returns cleanly to empty state
    movedAssign.clear();
    CHECK(movedAssign.empty() && movedAssign.keepsPromise());
}

void testRangeAdapters() {
    dsa::adapters::SortedProductPriceIndex priceIdx;
    priceIdx.bulkLoad({
        {"S3", "Monitor", 5000000, 4},
        {"S1", "Cable", 150000, 20},
        {"S2", "Mouse", 800000, 10},
        {"S4", "Keyboard", 800000, 8},
    });
    CHECK(priceIdx.size() == 4);
    const auto midItems = priceIdx.queryByPriceRange(500000, 1000000);
    CHECK(midItems.size() == 2);
    CHECK(midItems[0].sku == "S2" && midItems[1].sku == "S4");  // stability preserved

    dsa::adapters::SortedOrderTimeIndex timeIdx;
    timeIdx.bulkLoad({
        {"O3", 300, 3000, domain::ports::OrderStatus::Delivered},
        {"O1", 100, 1000, domain::ports::OrderStatus::Confirmed},
        {"O2", 200, 2000, domain::ports::OrderStatus::Shipped},
    });
    CHECK(timeIdx.size() == 3);
    const auto orders = timeIdx.queryByTimeRange(100, 200);
    CHECK(orders.size() == 2 && orders[0].orderId == "O1" && orders[1].orderId == "O2");

    dsa::adapters::PrefixSumRevenueAdapter revAdapter;
    revAdapter.build({{20, 200}, {10, 100}, {20, 50}, {30, 300}});
    CHECK(revAdapter.bucketCount() == 3);
    CHECK(revAdapter.queryTotalRevenue(10, 20) == 350);
}

}  // namespace

int main() {
    testMergeSortBasicAndStability();
    testBinarySearchRange();
    testPrefixSumRuleOfFiveAndQueries();
    testRangeAdapters();

    std::cout << "[Han DSA Tests] Passed: " << gPassed << ", Failed: " << gFailed << "\n";
    return gFailed == 0 ? 0 : 1;
}
