#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "dsa/Trie.hpp"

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

using dsa::Trie;

// 1. Test insert, chuan hoa chu hoa, chong trung lap va ngoai le dau vao
void testInsertAndValidation() {
    Trie trie;
    ASSERT_TRUE(trie.keepsPromise());
    ASSERT_TRUE(trie.empty());
    ASSERT_EQ(trie.size(), 0);
    ASSERT_EQ(trie.nodeCount(), 1);

    ASSERT_TRUE(trie.insert("sku-a10"));
    ASSERT_TRUE(trie.contains("SKU-A10"));
    ASSERT_TRUE(trie.contains("sku-a10"));
    ASSERT_TRUE(!trie.insert("SKU-A10"));  // trung lap -> false, khong tang size
    ASSERT_EQ(trie.size(), 1);
    ASSERT_EQ(trie.countWithPrefix("SKU"), 1);

    ASSERT_THROWS(trie.insert(""), std::invalid_argument);
    ASSERT_THROWS(trie.insert("SKU 01"), std::invalid_argument);
    ASSERT_THROWS(trie.insert("SKU@01"), std::invalid_argument);
    ASSERT_TRUE(!trie.contains(""));
    ASSERT_TRUE(!trie.contains("SKU 01"));
    ASSERT_TRUE(trie.verifyIntegrity());
}

// 2. Test startsWith, countWithPrefix, suggestTopK va cac truong hop bien
void testPrefixSuggestionsAndEdgeCases() {
    Trie trie;
    ASSERT_TRUE(!trie.startsWith(""));
    ASSERT_EQ(trie.countWithPrefix(""), 0);
    ASSERT_EQ(trie.suggestTopK("", 5).size(), 0u);

    trie.insert("LAPTOP_PRO");
    trie.insert("LAP-02");
    trie.insert("LAP-01");
    trie.insert("LAP");
    trie.insert("MOUSE-01");

    ASSERT_TRUE(trie.startsWith("lap"));
    ASSERT_TRUE(trie.startsWith(""));
    ASSERT_TRUE(!trie.startsWith("KEY"));
    ASSERT_EQ(trie.countWithPrefix("LAP"), 4);
    ASSERT_EQ(trie.countWithPrefix("LAP-"), 2);
    ASSERT_EQ(trie.countWithPrefix(""), 5);

    const std::vector<std::string> top3 = trie.suggestTopK("lap", 3);
    ASSERT_EQ(top3.size(), 3u);
    ASSERT_EQ(top3[0], std::string("LAP"));
    ASSERT_EQ(top3[1], std::string("LAP-01"));
    ASSERT_EQ(top3[2], std::string("LAP-02"));

    const std::vector<std::string> allLap = trie.suggestTopK("LAP", 10);
    ASSERT_EQ(allLap.size(), 4u);
    ASSERT_EQ(allLap[3], std::string("LAPTOP_PRO"));

    const std::vector<std::string> rootTop2 = trie.suggestTopK("", 2);
    ASSERT_EQ(rootTop2.size(), 2u);
    ASSERT_EQ(rootTop2[0], std::string("LAP"));
    ASSERT_EQ(rootTop2[1], std::string("LAP-01"));

    ASSERT_EQ(trie.suggestTopK("LAP", 0).size(), 0u);
    ASSERT_EQ(trie.suggestTopK("UNKNOWN", 5).size(), 0u);
    ASSERT_EQ(trie.suggestTopK("LAP 123", 5).size(), 0u);
    ASSERT_THROWS(trie.suggestTopK("LAP", -1), std::invalid_argument);
    ASSERT_TRUE(trie.verifyIntegrity());
}

// 3. Test remove an toan: giu tien to chung, xoa sach nhanh va thu hoi node
void testSafeRemoveAndNodeReclamation() {
    Trie trie;
    trie.insert("AB");
    trie.insert("ABC");
    trie.insert("ABD");
    const int nodesWithAll = trie.nodeCount();

    ASSERT_TRUE(!trie.remove(""));
    ASSERT_TRUE(!trie.remove("A"));
    ASSERT_TRUE(!trie.remove("ABX"));

    // Xoa tu ngan "AB" nhung phai giu nguyen "ABC" va "ABD"
    ASSERT_TRUE(trie.remove("AB"));
    ASSERT_TRUE(!trie.contains("AB"));
    ASSERT_TRUE(trie.contains("ABC"));
    ASSERT_TRUE(trie.contains("ABD"));
    ASSERT_EQ(trie.countWithPrefix("AB"), 2);
    ASSERT_EQ(trie.nodeCount(), nodesWithAll);

    // Xoa "ABC" -> thu hoi dung 1 node ('C')
    ASSERT_TRUE(trie.remove("ABC"));
    ASSERT_TRUE(!trie.contains("ABC"));
    ASSERT_TRUE(trie.contains("ABD"));
    ASSERT_EQ(trie.nodeCount(), nodesWithAll - 1);

    // Xoa not "ABD" -> thu hoi sach ve chi con 1 root node
    ASSERT_TRUE(trie.remove("ABD"));
    ASSERT_TRUE(trie.empty());
    ASSERT_EQ(trie.nodeCount(), 1);
    ASSERT_EQ(trie.countWithPrefix("A"), 0);
    ASSERT_TRUE(trie.verifyIntegrity());
}

// 4. Test Rule of Five: Copy, Copy-Assign, Self-Copy, Move, Move-Assign, Tai su dung
void testRuleOfFiveLifecycle() {
    Trie original;
    original.insert("SKU-01");
    original.insert("SKU-02");
    original.insert("CAM-01");

    // Copy constructor doc lap bo nho
    Trie copied(original);
    ASSERT_TRUE(copied.keepsPromise());
    ASSERT_EQ(copied.size(), 3);
    copied.remove("SKU-01");
    copied.insert("SKU-99");
    ASSERT_TRUE(original.contains("SKU-01"));
    ASSERT_TRUE(!original.contains("SKU-99"));
    ASSERT_TRUE(!copied.contains("SKU-01"));
    ASSERT_TRUE(copied.contains("SKU-99"));

    // Copy assignment ghi de + tu gan
    Trie assigned;
    assigned.insert("OLD-1");
    assigned = original;
    ASSERT_TRUE(assigned.keepsPromise());
    ASSERT_TRUE(!assigned.contains("OLD-1"));
    ASSERT_TRUE(assigned.contains("CAM-01"));

    Trie* selfPtr = &assigned;
    assigned = *selfPtr;
    ASSERT_TRUE(assigned.keepsPromise());
    ASSERT_EQ(assigned.size(), 3);

    // Move constructor
    Trie moved(std::move(copied));
    ASSERT_TRUE(moved.keepsPromise());
    ASSERT_TRUE(copied.keepsPromise());
    ASSERT_TRUE(copied.empty());
    ASSERT_EQ(copied.nodeCount(), 0);
    ASSERT_EQ(moved.size(), 3);
    ASSERT_TRUE(moved.contains("SKU-99"));

    // Tai su dung doi tuong sau khi bi move
    ASSERT_TRUE(copied.insert("NEW-AFTER-MOVE"));
    ASSERT_TRUE(copied.contains("NEW-AFTER-MOVE"));
    ASSERT_TRUE(copied.keepsPromise());

    // Move assignment
    Trie moveTarget;
    moveTarget.insert("TEMP-1");
    moveTarget = std::move(moved);
    ASSERT_TRUE(moveTarget.keepsPromise());
    ASSERT_TRUE(moved.keepsPromise());
    ASSERT_TRUE(moveTarget.contains("SKU-99"));
    ASSERT_TRUE(!moveTarget.contains("TEMP-1"));
    ASSERT_TRUE(moved.empty());
    ASSERT_TRUE(moveTarget.suggestTopK("SKU", 5).size() == 2u);

    moveTarget.clear();
    ASSERT_TRUE(moveTarget.empty());
    ASSERT_EQ(moveTarget.nodeCount(), 1);
    ASSERT_TRUE(moveTarget.verifyIntegrity());
}

// 5. Stress test 1.000 ma SKU: chen, goi y, xoa mot nua va kiem tra invariant
void testStress1000Words() {
    Trie trie;
    for (int i = 0; i < 1000; ++i) {
        const std::string sku = "PRD-" + std::to_string(1000 + i);
        ASSERT_TRUE(trie.insert(sku));
    }
    ASSERT_EQ(trie.size(), 1000);
    ASSERT_EQ(trie.countWithPrefix("PRD-12"), 100);

    const std::vector<std::string> top5 = trie.suggestTopK("PRD-12", 5);
    ASSERT_EQ(top5.size(), 5u);
    ASSERT_EQ(top5[0], std::string("PRD-1200"));
    ASSERT_EQ(top5[4], std::string("PRD-1204"));

    for (int i = 0; i < 500; ++i) {
        const std::string sku = "PRD-" + std::to_string(1000 + i * 2);
        ASSERT_TRUE(trie.remove(sku));
    }
    ASSERT_EQ(trie.size(), 500);
    ASSERT_EQ(trie.countWithPrefix("PRD-12"), 50);
    ASSERT_TRUE(trie.verifyIntegrity());
}

}  // namespace

int main() {
    testInsertAndValidation();
    testPrefixSuggestionsAndEdgeCases();
    testSafeRemoveAndNodeReclamation();
    testRuleOfFiveLifecycle();
    testStress1000Words();

    std::cout << "[Long DSA Trie Tests] Passed: " << gPassed << ", Failed: " << gFailed << "\n";
    return gFailed == 0 ? 0 : 1;
}
