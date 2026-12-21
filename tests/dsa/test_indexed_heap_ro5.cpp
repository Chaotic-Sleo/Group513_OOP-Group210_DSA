#include <algorithm>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include "dsa/IndexedHeap.hpp"

namespace {

int gPassed = 0;

void requireTrue(bool condition, const char* expr, int line) {
    if (!condition) {
        std::cerr << "[FAIL] Line " << line << ": " << expr << "\n";
        std::exit(1);
    }
    ++gPassed;
}

#define CHECK(expr) requireTrue((expr), #expr, __LINE__)

template <typename K, typename V, typename Comp>
void assignSelfCopy(dsa::IndexedHeap<K, V, Comp>& target,
                    const dsa::IndexedHeap<K, V, Comp>& alias) {
    target = alias;
}

template <typename K, typename V, typename Comp>
void assignSelfMove(dsa::IndexedHeap<K, V, Comp>& target,
                    dsa::IndexedHeap<K, V, Comp>& alias) {
    target = std::move(alias);
}

template <typename Fn>
void expectThrows(Fn&& fn) {
    bool threw = false;
    try {
        fn();
    } catch (const std::exception&) {
        threw = true;
    }
    CHECK(threw);
}

void testRuleOfFiveAndPopTopKeySync() {
    dsa::IndexedHeap<std::string, int, std::greater<int>> h(8);
    h.push("ORD-1", 10);
    h.push("ORD-2", 50);
    h.push("ORD-3", 30);
    h.push("ORD-4", 70);
    h.verifyIntegrity();

    CHECK(h.peekTop().key == "ORD-4");
    auto top = h.popTopEntry();
    CHECK(top.key == "ORD-4" && top.value == 70);
    h.verifyIntegrity();

    h.update("ORD-1", 95);
    h.verifyIntegrity();
    CHECK(h.peekTop().key == "ORD-1");

    // 1. Copy constructor -> independent mutation
    auto copyCtor(h);
    copyCtor.verifyIntegrity();
    copyCtor.push("ORD-COPY", 200);
    CHECK(copyCtor.size() == 4);
    CHECK(h.size() == 3);
    CHECK(!h.contains("ORD-COPY"));

    // 2. Copy assignment + self-copy
    dsa::IndexedHeap<std::string, int, std::greater<int>> copyAssign(8);
    copyAssign.push("OLD", 1);
    copyAssign = h;
    copyAssign.verifyIntegrity();
    CHECK(copyAssign.size() == 3);
    assignSelfCopy(copyAssign, copyAssign);
    copyAssign.verifyIntegrity();

    // 3. Move constructor + moved-from reuse
    auto movedCtor(std::move(copyAssign));
    movedCtor.verifyIntegrity();
    CHECK(movedCtor.size() == 3);
    CHECK(copyAssign.keepsPromise());
    CHECK(copyAssign.empty());
    copyAssign.push("REUSED", 42);
    copyAssign.verifyIntegrity();

    // 4. Move assignment + self-move
    dsa::IndexedHeap<std::string, int, std::greater<int>> movedAssign(8);
    movedAssign.push("STALE", 5);
    movedAssign = std::move(movedCtor);
    movedAssign.verifyIntegrity();
    CHECK(movedAssign.size() == 3);
    assignSelfMove(movedAssign, movedAssign);
    movedAssign.verifyIntegrity();

    expectThrows([&]() { movedAssign.push("ORD-1", 1); });
    expectThrows([&]() { movedAssign.remove("MISSING"); });
    expectThrows([&]() { movedAssign.update("MISSING", 10); });
}

void testRandomizedOracleStress5000Ops() {
    dsa::IndexedHeap<std::string, int, std::greater<int>> heap(8);
    std::unordered_map<std::string, int> oracle;
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> opDist(0, 99);
    std::uniform_int_distribution<int> valDist(0, 100000);
    std::uniform_int_distribution<int> idDist(0, 499);

    for (int step = 0; step < 5000; ++step) {
        const int op = opDist(rng);
        const std::string key = "ORD-" + std::to_string(idDist(rng));

        if (op < 40) {
            const int val = valDist(rng);
            if (oracle.find(key) == oracle.end()) {
                heap.push(key, val);
                oracle[key] = val;
            }
        } else if (op < 65) {
            if (!oracle.empty()) {
                auto it = oracle.begin();
                std::advance(it, static_cast<std::ptrdiff_t>(step % oracle.size()));
                const int newVal = valDist(rng);
                heap.update(it->first, newVal);
                it->second = newVal;
            }
        } else if (op < 85) {
            if (!oracle.empty()) {
                auto it = oracle.begin();
                std::advance(it, static_cast<std::ptrdiff_t>(step % oracle.size()));
                heap.remove(it->first);
                oracle.erase(it);
            }
        } else {
            if (!oracle.empty()) {
                int bestVal = -1;
                for (const auto& kv : oracle) {
                    if (kv.second > bestVal) {
                        bestVal = kv.second;
                    }
                }
                const auto popped = heap.popTopEntry();
                CHECK(popped.value == bestVal);
                CHECK(oracle.at(popped.key) == popped.value);
                oracle.erase(popped.key);
            }
        }

        CHECK(heap.size() == oracle.size());
        if (step % 50 == 0) {
            heap.verifyIntegrity();
        }
    }

    heap.verifyIntegrity();
    while (!heap.empty()) {
        const auto popped = heap.popTopEntry();
        CHECK(oracle.at(popped.key) == popped.value);
        oracle.erase(popped.key);
    }
    CHECK(oracle.empty());
}

}  // namespace

int main() {
    testRuleOfFiveAndPopTopKeySync();
    testRandomizedOracleStress5000Ops();
    std::cout << "[PASS] test_indexed_heap_ro5: Passed: " << gPassed << ", Failed: 0\n";
    return 0;
}
