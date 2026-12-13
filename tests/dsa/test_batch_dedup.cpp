#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "domain/Inventory.hpp"
#include "domain/Money.hpp"
#include "domain/Product.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "dsa/adapters/HashSkuFrequencyCounter.hpp"
#include "dsa/adapters/ProductHashIndex.hpp"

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

void testSmallBatchEdgeCases() {
    auto index = std::make_unique<dsa::adapters::ProductHashIndex>();
    domain::Inventory inv(std::move(index));
    dsa::adapters::HashSkuFrequencyCounter counter;

    // Empty batch
    const domain::BatchImportReport emptyReport = inv.importBatch({}, counter);
    CHECK_EQ(emptyReport.totalRows, std::size_t{0});
    CHECK_EQ(emptyReport.acceptedCount, std::size_t{0});
    CHECK_EQ(emptyReport.duplicateCount, std::size_t{0});
    CHECK_EQ(emptyReport.invalidCount, std::size_t{0});

    // Seed existing product
    inv.addProduct(domain::Product(
        domain::Sku("SKU-0001"), "Base Item", domain::Money(10000, domain::Currency::VND), domain::Quantity(5)));

    const std::vector<domain::ProductImportRow> rows{
        {"sku-0001", "Pre-existing Conflict", 99999, domain::Currency::VND, 1},
        {"SKU-0002", "New Item A", 20000, domain::Currency::VND, 8},
        {" sku-0002 ", "Dup Item A", 20000, domain::Currency::VND, 3},
        {"SKU-0003", "Bad Empty Name", 20000, domain::Currency::VND, 1},
        {"", "Empty SKU", 20000, domain::Currency::VND, 1},
        {"SKU-0004", "Neg Stock", 20000, domain::Currency::VND, -1},
    };
    std::vector<domain::ProductImportRow> adjusted = rows;
    adjusted[3].name = "   ";

    const domain::BatchImportReport report = inv.importBatch(adjusted, counter);
    CHECK_EQ(report.totalRows, std::size_t{6});
    CHECK_EQ(report.acceptedCount, std::size_t{1});
    CHECK_EQ(report.duplicateCount, std::size_t{2});
    CHECK_EQ(report.existingInventoryConflictCount, std::size_t{1});
    CHECK_EQ(report.intraBatchDuplicateCount, std::size_t{1});
    CHECK_EQ(report.invalidCount, std::size_t{3});
    CHECK_EQ(inv.productCount(), std::size_t{2});
    CHECK_EQ(inv.requireProduct(domain::Sku("SKU-0001")).unitPrice().amount(), 10000);
    CHECK_EQ(report.duplicateFrequencies.size(), std::size_t{1});
    CHECK_EQ(report.duplicateFrequencies[0].sku.value(), std::string("SKU-0002"));
    CHECK_EQ(report.duplicateFrequencies[0].count, std::size_t{2});
}

void testLargeScaleBatchDeduplication(std::size_t uniqueCount) {
    auto index = std::make_unique<dsa::adapters::ProductHashIndex>();
    index->reserve(uniqueCount);
    domain::Inventory inv(std::move(index));

    dsa::adapters::HashSkuFrequencyCounter counter;
    counter.reserve(uniqueCount);

    std::vector<domain::ProductImportRow> rows;
    rows.reserve(uniqueCount + 250);

    for (std::size_t i = 0; i < uniqueCount; ++i) {
        rows.push_back(domain::ProductImportRow{
            "SKU-" + std::to_string(i),
            "Product " + std::to_string(i),
            static_cast<std::int64_t>((i + 1) * 100),
            domain::Currency::VND,
            static_cast<std::int64_t>((i % 50) + 1),
        });
    }
    // Inject 200 duplicates + 50 invalid rows
    for (std::size_t i = 0; i < 200; ++i) {
        rows.push_back(domain::ProductImportRow{
            "sku-" + std::to_string(i % 20),
            "Dup Row",
            1000,
            domain::Currency::VND,
            1,
        });
    }
    for (std::size_t i = 0; i < 50; ++i) {
        rows.push_back(domain::ProductImportRow{
            "INVALID SKU " + std::to_string(i),
            "Bad",
            1000,
            domain::Currency::VND,
            1,
        });
    }

    const domain::BatchImportReport report = inv.importBatch(rows, counter);
    CHECK_EQ(report.totalRows, uniqueCount + 250);
    CHECK_EQ(report.acceptedCount, uniqueCount);
    CHECK_EQ(report.duplicateCount, std::size_t{200});
    CHECK_EQ(report.intraBatchDuplicateCount, std::size_t{200});
    CHECK_EQ(report.invalidCount, std::size_t{50});
    CHECK_EQ(inv.productCount(), uniqueCount);
    CHECK_EQ(report.duplicateFrequencies.size(), std::size_t{20});
    CHECK_EQ(counter.countOf(domain::Sku("SKU-0")), std::size_t{11});
}

}  // namespace

int main() {
    testSmallBatchEdgeCases();
    testLargeScaleBatchDeduplication(10000);
    testLargeScaleBatchDeduplication(100000);

    std::cout << "[test_batch_dedup] Passed: " << g_passed
              << ", Failed: " << g_failed << '\n';
    return g_failed == 0 ? 0 : 1;
}
