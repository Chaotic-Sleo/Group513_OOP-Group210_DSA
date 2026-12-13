#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "domain/Inventory.hpp"
#include "domain/Money.hpp"
#include "domain/Product.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "fakes/FakeProductIndex.hpp"
#include "fakes/FakeSkuFrequencyCounter.hpp"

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
#define CHECK_THROWS(stmt, ExType)                                             \
    do {                                                                       \
        bool caught = false;                                                   \
        try {                                                                  \
            stmt;                                                              \
        } catch (const ExType&) {                                              \
            caught = true;                                                     \
        }                                                                      \
        check(caught, #stmt " throws " #ExType, __FILE__, __LINE__);           \
    } while (false)

void testMoneyValueObject() {
    using domain::Currency;
    using domain::Money;

    const Money zeroVnd(0, Currency::VND);
    CHECK_TRUE(zeroVnd.isZero());
    CHECK_EQ(zeroVnd.format(), std::string("0 VND"));

    const Money p1(15000, Currency::VND);
    const Money p2(25000, Currency::VND);
    const Money p3(15000, Currency::VND);
    const Money usd(15000, Currency::USD);

    CHECK_TRUE(p1 == p3);
    CHECK_TRUE(p1 != p2);
    CHECK_TRUE(p1 != usd);
    CHECK_TRUE(p1 < p2);
    CHECK_EQ(p1.add(p2).amount(), 40000);
    CHECK_EQ(p2.subtract(p1).amount(), 10000);
    CHECK_EQ(p1.multiply(3).amount(), 45000);
    CHECK_EQ(p1.multiply(0).amount(), 0);

    CHECK_THROWS(Money(-1, Currency::VND), std::invalid_argument);
    CHECK_THROWS(p1.add(usd), std::invalid_argument);
    CHECK_THROWS(p1.subtract(usd), std::invalid_argument);
    CHECK_THROWS(p1.subtract(p2), std::invalid_argument);
    CHECK_THROWS((void)(p1 < usd), std::invalid_argument);
    CHECK_THROWS(p1.multiply(-2), std::invalid_argument);

    const Money huge(std::numeric_limits<std::int64_t>::max(), Currency::VND);
    CHECK_THROWS(huge.add(Money(1, Currency::VND)), std::overflow_error);
    CHECK_THROWS(huge.multiply(2), std::overflow_error);
}

void testSkuAndQuantityValueObjects() {
    using domain::Quantity;
    using domain::Sku;

    const Sku normalized("  sku-ab_12 \t\n");
    const Sku canonical("SKU-AB_12");
    CHECK_TRUE(normalized == canonical);
    CHECK_EQ(normalized.value(), std::string("SKU-AB_12"));

    CHECK_THROWS(Sku(""), std::invalid_argument);
    CHECK_THROWS(Sku("   \t\n "), std::invalid_argument);
    CHECK_THROWS(Sku("SKU 001"), std::invalid_argument);
    CHECK_THROWS(Sku("SKU@001"), std::invalid_argument);

    const Quantity q0(0);
    const Quantity q5(5);
    const Quantity q8(8);
    CHECK_TRUE(q0.isZero());
    CHECK_TRUE(q5 < q8);
    CHECK_EQ(q5.add(q8).value(), 13);
    CHECK_EQ(q8.subtract(q5).value(), 3);

    CHECK_THROWS(Quantity(-1), std::invalid_argument);
    CHECK_THROWS(q5.subtract(q8), std::invalid_argument);
    const Quantity maxQ(std::numeric_limits<std::int64_t>::max());
    CHECK_THROWS(maxQ.add(Quantity(1)), std::overflow_error);
}

void testProductStockInvariantsAndExceptionSafety() {
    using domain::Currency;
    using domain::Money;
    using domain::Product;
    using domain::Quantity;
    using domain::Sku;

    CHECK_THROWS(
        Product(Sku("SKU-01"), "   ", Money(100, Currency::VND), Quantity(10)),
        std::invalid_argument);

    Product item(Sku(" sku-01 "), "  Wireless Mouse  ", Money(250000, Currency::VND), Quantity(10));
    CHECK_EQ(item.sku().value(), std::string("SKU-01"));
    CHECK_EQ(item.name(), std::string("Wireless Mouse"));
    CHECK_EQ(item.physicalStock().value(), 10);
    CHECK_EQ(item.reservedStock().value(), 0);
    CHECK_EQ(item.availableStock().value(), 10);

    // Reserve full available boundary (10/10)
    item.reserve(Quantity(10));
    CHECK_EQ(item.reservedStock().value(), 10);
    CHECK_EQ(item.availableStock().value(), 0);

    // Rejected reserve keeps state intact
    CHECK_THROWS(item.reserve(Quantity(1)), std::domain_error);
    CHECK_EQ(item.reservedStock().value(), 10);
    CHECK_EQ(item.physicalStock().value(), 10);

    // Rejected zero mutations
    CHECK_THROWS(item.restock(Quantity(0)), std::invalid_argument);
    CHECK_THROWS(item.reserve(Quantity(0)), std::invalid_argument);
    CHECK_THROWS(item.releaseReservation(Quantity(0)), std::invalid_argument);
    CHECK_THROWS(item.commitReservation(Quantity(0)), std::invalid_argument);

    // Partial release & commit
    item.releaseReservation(Quantity(4));
    CHECK_EQ(item.reservedStock().value(), 6);
    CHECK_EQ(item.availableStock().value(), 4);

    CHECK_THROWS(item.releaseReservation(Quantity(7)), std::domain_error);
    CHECK_THROWS(item.commitReservation(Quantity(7)), std::domain_error);
    CHECK_EQ(item.reservedStock().value(), 6);
    CHECK_EQ(item.physicalStock().value(), 10);

    item.commitReservation(Quantity(6));
    CHECK_EQ(item.reservedStock().value(), 0);
    CHECK_EQ(item.physicalStock().value(), 4);
    CHECK_EQ(item.availableStock().value(), 4);

    item.restock(Quantity(6));
    CHECK_EQ(item.physicalStock().value(), 10);

    // Currency change & blank rename rejected cleanly
    CHECK_THROWS(item.updateUnitPrice(Money(10, Currency::USD)), std::invalid_argument);
    CHECK_EQ(item.unitPrice().amount(), 250000);
    CHECK_THROWS(item.rename("   "), std::invalid_argument);
    CHECK_EQ(item.name(), std::string("Wireless Mouse"));
}

void testInventoryWithHandWrittenFakes() {
    using domain::BatchImportReport;
    using domain::Currency;
    using domain::Inventory;
    using domain::Money;
    using domain::Product;
    using domain::ProductImportRow;
    using domain::Quantity;
    using domain::Sku;
    using tests::fakes::FakeProductIndex;
    using tests::fakes::FakeSkuFrequencyCounter;

    CHECK_THROWS(Inventory(nullptr), std::invalid_argument);

    auto fakeIndex = std::make_unique<FakeProductIndex>();
    FakeProductIndex* rawFake = fakeIndex.get();
    Inventory inv(std::move(fakeIndex));

    inv.addProduct(Product(Sku("SKU-A"), "Keyboard", Money(500000, Currency::VND), Quantity(5)));
    CHECK_EQ(inv.productCount(), std::size_t{1});
    CHECK_TRUE(inv.contains(Sku("sku-a")));
    CHECK_EQ(rawFake->insertCalls, std::size_t{1});
    CHECK_EQ(rawFake->containsCalls, std::size_t{1});

    // Duplicate add rejected
    CHECK_THROWS(
        inv.addProduct(Product(Sku("SKU-A"), "Keyboard Dup", Money(500000, Currency::VND), Quantity(2))),
        std::invalid_argument);

    // Cannot remove while reservation active
    inv.reserveStock(Sku("SKU-A"), Quantity(2));
    CHECK_THROWS(inv.removeProduct(Sku("SKU-A")), std::domain_error);
    CHECK_TRUE(inv.contains(Sku("SKU-A")));

    inv.releaseReservation(Sku("SKU-A"), Quantity(2));
    inv.removeProduct(Sku("SKU-A"));
    CHECK_EQ(inv.productCount(), std::size_t{0});
    CHECK_EQ(rawFake->removeCalls, std::size_t{1});
    CHECK_THROWS(inv.requireProduct(Sku("SKU-A")), std::out_of_range);

    // SR2 Skip-and-Report batch reconciliation with FakeSkuFrequencyCounter
    inv.addProduct(Product(Sku("SKU-EXIST"), "Existing Item", Money(100, Currency::USD), Quantity(3)));

    const std::vector<ProductImportRow> batch{
        {"sku-new-1", "Mouse", 120000, Currency::VND, 10},
        {"  SKU-NEW-1 ", "Mouse Duplicate", 120000, Currency::VND, 5},
        {"sku-exist", "Conflict Existing", 200, Currency::USD, 1},
        {"bad sku", "Bad Space SKU", 100, Currency::VND, 1},
        {"sku-neg", "Negative Price", -50, Currency::VND, 1},
        {"sku-new-2", "Monitor", 3500000, Currency::VND, 4},
        {"SKU-NEW-1", "Mouse Triplicate", 120000, Currency::VND, 2},
    };

    FakeSkuFrequencyCounter fakeCounter;
    const BatchImportReport report = inv.importBatch(batch, fakeCounter);

    CHECK_EQ(fakeCounter.clearCalls, std::size_t{1});
    CHECK_EQ(fakeCounter.incrementCalls, std::size_t{5});
    CHECK_EQ(report.totalRows, std::size_t{7});
    CHECK_EQ(report.acceptedCount, std::size_t{2});
    CHECK_EQ(report.duplicateCount, std::size_t{3});
    CHECK_EQ(report.intraBatchDuplicateCount, std::size_t{2});
    CHECK_EQ(report.existingInventoryConflictCount, std::size_t{1});
    CHECK_EQ(report.invalidCount, std::size_t{2});
    CHECK_EQ(inv.productCount(), std::size_t{3});

    CHECK_EQ(report.duplicateFrequencies.size(), std::size_t{1});
    CHECK_EQ(report.duplicateFrequencies[0].sku.value(), std::string("SKU-NEW-1"));
    CHECK_EQ(report.duplicateFrequencies[0].count, std::size_t{3});
}

}  // namespace

int main() {
    testMoneyValueObject();
    testSkuAndQuantityValueObjects();
    testProductStockInvariantsAndExceptionSafety();
    testInventoryWithHandWrittenFakes();

    std::cout << "[test_inventory_invariants] Passed: " << g_passed
              << ", Failed: " << g_failed << '\n';
    return g_failed == 0 ? 0 : 1;
}
