#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "domain/Money.hpp"
#include "domain/Product.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "dsa/HashTable.hpp"
#include "dsa/adapters/SkuHasher.hpp"

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool cond, const char* expr, const char* file, int line) {
    if (!cond) {
        ++g_failed;
        std::cerr << "[FAIL] " << file << ":" << line << " -> " << expr << '\n';
    } else {
        ++g_passed;
    }
}

#define CHECK_TRUE(expr) check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)
#define CHECK_EQ(a, b) check((a) == (b), #a " == " #b, __FILE__, __LINE__)

struct ConstantZeroHasher {
    std::size_t operator()(int) const {
        return 0U;
    }
};

template <typename T>
void assignSelf(T& target, const T& source) {
    target = source;
}

template <typename T>
void moveAssignSelf(T& target, T&& source) {
    target = std::move(source);
}

void testEmptyAndSingleEdgeCases() {
    dsa::HashTable<std::string, int> table;
    CHECK_TRUE(table.empty());
    CHECK_EQ(table.size(), std::size_t{0});
    CHECK_TRUE(table.find("missing") == nullptr);
    CHECK_TRUE(!table.contains("missing"));
    CHECK_TRUE(!table.remove("missing"));
    CHECK_TRUE(table.entries().empty());

    CHECK_TRUE(table.insert("alpha", 10));
    CHECK_TRUE(!table.insert("alpha", 99));  // Duplicate keeps original value
    CHECK_EQ(*table.find("alpha"), 10);
    CHECK_EQ(table.size(), std::size_t{1});

    CHECK_TRUE(!table.insertOrAssign("alpha", 42));
    CHECK_EQ(*table.find("alpha"), 42);
    CHECK_TRUE(table.insertOrAssign("beta", 77));
    CHECK_EQ(table.size(), std::size_t{2});

    const std::vector<std::pair<std::string, int>> allEntries = table.entries();
    CHECK_EQ(allEntries.size(), std::size_t{2});

    CHECK_TRUE(table.remove("alpha"));
    CHECK_TRUE(!table.remove("alpha"));
    CHECK_TRUE(table.find("alpha") == nullptr);
    CHECK_EQ(*table.find("beta"), 77);
    CHECK_EQ(table.size(), std::size_t{1});

    // Negative integer keys must hash safely as unsigned without out-of-bounds bucket index
    dsa::HashTable<int, int> intTable;
    for (int k = -25; k < 25; ++k) {
        CHECK_TRUE(intTable.insert(k, k * 2));
    }
    CHECK_EQ(intTable.size(), std::size_t{50});
    CHECK_EQ(*intTable.find(-25), -50);
    CHECK_EQ(*intTable.find(-1), -2);
    CHECK_EQ(*intTable.find(24), 48);
}

void testLinearProbingAndTombstoneReuse() {
    // Force every key to hash to bucket 0 to verify probe chains across tombstones.
    dsa::HashTable<int, std::string, ConstantZeroHasher> table(16);

    for (int i = 1; i <= 5; ++i) {
        CHECK_TRUE(table.insert(i, "v" + std::to_string(i)));
    }
    CHECK_EQ(table.size(), std::size_t{5});

    // Delete middle element in probe chain (key 3)
    CHECK_TRUE(table.remove(3));
    CHECK_EQ(table.size(), std::size_t{4});
    CHECK_EQ(table.tombstoneCount(), std::size_t{1});
    CHECK_TRUE(table.find(3) == nullptr);

    // Keys after tombstone in probe chain must still be reachable
    CHECK_EQ(*table.find(4), std::string("v4"));
    CHECK_EQ(*table.find(5), std::string("v5"));

    // Inserting key 6 should reuse the tombstone instead of growing tombstones
    CHECK_TRUE(table.insert(6, "v6"));
    CHECK_EQ(table.size(), std::size_t{5});
    CHECK_EQ(table.tombstoneCount(), std::size_t{0});
    CHECK_EQ(*table.find(6), std::string("v6"));

    // Deleting then re-inserting key 4 updates properly without duplicate
    CHECK_TRUE(table.remove(4));
    CHECK_TRUE(table.insert(5, "dup5") == false);
    CHECK_EQ(*table.find(5), std::string("v5"));
    CHECK_TRUE(table.insert(4, "v4-new"));
    CHECK_EQ(*table.find(4), std::string("v4-new"));
}

void testTombstoneCleanupRehashAndScale() {
    dsa::HashTable<int, int> table(16);

    // Heavy insert-delete churn with small live set should clean tombstones without blowing up capacity
    for (int round = 0; round < 50; ++round) {
        const int base = round * 10;
        for (int j = 0; j < 10; ++j) {
            CHECK_TRUE(table.insert(base + j, base + j));
        }
        for (int j = 0; j < 10; ++j) {
            CHECK_TRUE(table.remove(base + j));
        }
    }
    CHECK_EQ(table.size(), std::size_t{0});
    CHECK_TRUE(table.capacity() <= std::size_t{64});

    // Scale test across multiple rehashes (20,000 entries)
    for (int i = 0; i < 20000; ++i) {
        CHECK_TRUE(table.insert(i, i * 3 + 1));
    }
    CHECK_EQ(table.size(), std::size_t{20000});
    CHECK_TRUE(table.loadFactor() < 0.5);
    for (int i = 0; i < 20000; ++i) {
        const int* val = table.find(i);
        CHECK_TRUE(val != nullptr && *val == i * 3 + 1);
    }
    for (int i = 0; i < 10000; ++i) {
        CHECK_TRUE(table.remove(i));
    }
    CHECK_EQ(table.size(), std::size_t{10000});
    for (int i = 10000; i < 20000; ++i) {
        CHECK_TRUE(table.contains(i));
    }
}

void testRuleOfFiveLifecycle() {
    using domain::Money;
    using domain::Product;
    using domain::Quantity;
    using domain::Sku;
    using ProductTable = dsa::HashTable<Sku, Product, dsa::adapters::SkuHasher>;

    ProductTable original(16);
    for (int i = 0; i < 200; ++i) {
        const Sku sku("SKU-" + std::to_string(i));
        CHECK_TRUE(original.insert(
            sku, Product(sku, "Item " + std::to_string(i), Money(1000 + i, "VND"), Quantity(10))));
    }
    CHECK_TRUE(original.remove(Sku("SKU-50")));
    CHECK_EQ(original.size(), std::size_t{199});

    // 1. Copy constructor creates independent deep copy
    ProductTable copyConstructed(original);
    CHECK_EQ(copyConstructed.size(), std::size_t{199});
    CHECK_TRUE(copyConstructed.remove(Sku("SKU-10")));
    CHECK_TRUE(original.contains(Sku("SKU-10")));
    CHECK_TRUE(!copyConstructed.contains(Sku("SKU-10")));

    // 2. Copy assignment overwrites existing state & handles self-assignment
    ProductTable copyAssigned(16);
    copyAssigned.insert(
        Sku("OLD-1"), Product(Sku("OLD-1"), "Old", Money(50, "USD"), Quantity(1)));
    copyAssigned = original;
    CHECK_TRUE(!copyAssigned.contains(Sku("OLD-1")));
    CHECK_EQ(copyAssigned.size(), std::size_t{199});
    assignSelf(copyAssigned, copyAssigned);
    CHECK_EQ(copyAssigned.size(), std::size_t{199});
    CHECK_TRUE(copyAssigned.contains(Sku("SKU-199")));

    // 3. Move constructor transfers ownership & leaves source safely reusable
    ProductTable moveConstructed(std::move(copyConstructed));
    CHECK_EQ(moveConstructed.size(), std::size_t{198});
    CHECK_TRUE(copyConstructed.empty());
    CHECK_TRUE(copyConstructed.find(Sku("SKU-0")) == nullptr);
    CHECK_TRUE(copyConstructed.insert(
        Sku("REVIVED-1"), Product(Sku("REVIVED-1"), "Revived", Money(100, "VND"), Quantity(3))));
    CHECK_EQ(copyConstructed.size(), std::size_t{1});

    // 4. Move assignment handles self-move and releases previous buffer cleanly
    ProductTable moveAssigned(16);
    moveAssigned.insert(
        Sku("STALE-1"), Product(Sku("STALE-1"), "Stale", Money(200, "VND"), Quantity(2)));
    moveAssigned = std::move(moveConstructed);
    CHECK_EQ(moveAssigned.size(), std::size_t{198});
    CHECK_TRUE(!moveAssigned.contains(Sku("STALE-1")));
    moveAssignSelf(moveAssigned, std::move(moveAssigned));
    CHECK_EQ(moveAssigned.size(), std::size_t{198});
    CHECK_TRUE(moveAssigned.contains(Sku("SKU-199")));

    // 5. Clear resets cleanly
    moveAssigned.clear();
    CHECK_TRUE(moveAssigned.empty());
    CHECK_EQ(moveAssigned.tombstoneCount(), std::size_t{0});
}

}  // namespace

int main() {
    testEmptyAndSingleEdgeCases();
    testLinearProbingAndTombstoneReuse();
    testTombstoneCleanupRehashAndScale();
    testRuleOfFiveLifecycle();

    std::cout << "[test_hashtable_ro5] Passed: " << g_passed
              << ", Failed: " << g_failed << '\n';
    return g_failed == 0 ? 0 : 1;
}
