#include <cstdio>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "domain/PolicyFactory.hpp"
#include "infrastructure/CsvStorage.hpp"
#include "infrastructure/FileAuditLogger.hpp"
#include "infrastructure/SystemClock.hpp"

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

using domain::PolicyFactory;
using domain::ports::AuditEntry;
using domain::ports::IPricingPolicy;
using domain::ports::OrderRecord;
using domain::ports::PolicyCategory;
using domain::ports::PolicyConfigRecord;
using domain::ports::ProductRecord;
using infrastructure::CsvStorage;
using infrastructure::FileAuditLogger;
using infrastructure::SystemClock;

struct TempFileCleanup {
    std::vector<std::string> paths;
    ~TempFileCleanup() {
        for (const auto& p : paths) {
            std::remove(p.c_str());
        }
    }
};

std::string readWholeFile(const std::string& path) {
    std::ifstream in(path);
    std::string content;
    std::string line;
    while (std::getline(in, line)) {
        content += line + "\n";
    }
    return content;
}

// 1. Test CsvStorage round-trip for products (including quotes/commas), orders, and policies
void testCsvStorageRoundTrip() {
    TempFileCleanup cleanup;
    const std::string prodPath = "tmp_dat_products.csv";
    const std::string ordPath = "tmp_dat_orders.csv";
    const std::string polPath = "tmp_dat_policies.csv";
    cleanup.paths = {prodPath, ordPath, polPath};

    ASSERT_THROWS(CsvStorage("", ordPath, polPath), std::invalid_argument);
    ASSERT_THROWS(CsvStorage(prodPath, "", polPath), std::invalid_argument);
    ASSERT_THROWS(CsvStorage(prodPath, ordPath, ""), std::invalid_argument);

    CsvStorage storage(prodPath, ordPath, polPath);
    ASSERT_TRUE(storage.keepsPromise());
    ASSERT_EQ(CsvStorage::activeOpenHandles(), 0);

    const std::vector<ProductRecord> products = {
        {"LAP-100001", "Laptop Pro 16\", Silver, 32GB", 35000000, "VND", 20, 4},
        {"MOU-100002", "Wireless Mouse", 450000, "VND", 0, 0}
    };
    storage.saveProducts(products);
    ASSERT_EQ(CsvStorage::activeOpenHandles(), 0);

    const std::vector<ProductRecord> loadedProducts = storage.loadProducts();
    ASSERT_EQ(CsvStorage::activeOpenHandles(), 0);
    ASSERT_EQ(loadedProducts.size(), 2u);
    ASSERT_EQ(loadedProducts[0], products[0]);
    ASSERT_EQ(loadedProducts[1], products[1]);

    const std::vector<OrderRecord> orders = {
        {"ORD-0001", "CUS-01", 1730000100, 10, 1250000, "VND", "Confirmed"},
        {"ORD-0002", "CUS-02", 1730000200, 5, 0, "VND", "Cancelled"}
    };
    storage.saveOrders(orders);
    const std::vector<OrderRecord> loadedOrders = storage.loadOrders();
    ASSERT_EQ(loadedOrders.size(), 2u);
    ASSERT_EQ(loadedOrders[0], orders[0]);
    ASSERT_EQ(loadedOrders[1], orders[1]);

    const std::vector<PolicyConfigRecord> configs = {
        {"PROMO-10", "percentage_discount", "percent", "10", ""},
        {"SHIP-FREE", "free_shipping_threshold", "base_fee", "30000", "500000"}
    };
    storage.savePolicyConfigs(configs);
    const std::vector<PolicyConfigRecord> loadedConfigs = storage.loadPolicyConfigs();
    ASSERT_EQ(loadedConfigs.size(), 2u);
    ASSERT_EQ(loadedConfigs[0], configs[0]);
    ASSERT_EQ(loadedConfigs[1], configs[1]);
    ASSERT_EQ(CsvStorage::activeOpenHandles(), 0);
}

// 2. Test RAII handle closure when CsvStorage throws on malformed input or invalid save
void testCsvStorageRaiiOnExceptions() {
    TempFileCleanup cleanup;
    const std::string badProdPath = "tmp_dat_bad_products.csv";
    const std::string ordPath = "tmp_dat_unused_orders.csv";
    const std::string polPath = "tmp_dat_unused_policies.csv";
    cleanup.paths = {badProdPath, ordPath, polPath};

    // Write malformed CSV (invalid integer on row 2)
    {
        std::ofstream out(badProdPath, std::ios::trunc);
        out << "sku,name,price_cents,currency,physical_stock,reserved_stock\n";
        out << "SKU-1,Good Item,1000,VND,10,2\n";
        out << "SKU-2,Corrupt Price,NOT_A_NUMBER,VND,5,0\n";
    }

    CsvStorage storage(badProdPath, ordPath, polPath);
    ASSERT_THROWS(storage.loadProducts(), std::runtime_error);
    // RAII proof: even after exception mid-parse, handle counter returned to 0
    ASSERT_EQ(CsvStorage::activeOpenHandles(), 0);
    // Proof on Windows: file is NOT locked -> can immediately be removed
    ASSERT_EQ(std::remove(badProdPath.c_str()), 0);

    // Malformed invariant row (reserved > physical)
    {
        std::ofstream out(badProdPath, std::ios::trunc);
        out << "sku,name,price_cents,currency,physical_stock,reserved_stock\n";
        out << "SKU-3,Bad Stock,1000,VND,2,5\n";
    }
    ASSERT_THROWS(storage.loadProducts(), std::runtime_error);
    ASSERT_EQ(CsvStorage::activeOpenHandles(), 0);

    // Invalid record passed to saveProducts throws & still closes handle cleanly
    const std::vector<ProductRecord> invalidProducts = {
        {"SKU-OK", "Valid", 100, "VND", 5, 1},
        {"", "Empty SKU", 100, "VND", 5, 1}
    };
    ASSERT_THROWS(storage.saveProducts(invalidProducts), std::invalid_argument);
    ASSERT_EQ(CsvStorage::activeOpenHandles(), 0);

    // Missing file throws runtime_error and keeps handle count at 0
    CsvStorage missing("non_existent_dir_dat/missing.csv", ordPath, polPath);
    ASSERT_THROWS(missing.loadProducts(), std::runtime_error);
    ASSERT_EQ(CsvStorage::activeOpenHandles(), 0);
}

// 3. Test FileAuditLogger RAII: normal scope exit, exception unwind, move transfer, invalid entry
void testFileAuditLoggerRaii() {
    TempFileCleanup cleanup;
    const std::string logPath = "tmp_dat_audit.log";
    cleanup.paths = {logPath};

    ASSERT_THROWS(FileAuditLogger(""), std::invalid_argument);
    ASSERT_THROWS(FileAuditLogger("non_existent_dir_dat/audit.log"), std::runtime_error);
    ASSERT_EQ(FileAuditLogger::activeOpenLoggers(), 0);

    // AuditEntry invariant checks
    ASSERT_THROWS(AuditEntry(-1, "sys", "ACT", "ID-1"), std::invalid_argument);
    ASSERT_THROWS(AuditEntry(100, "", "ACT", "ID-1"), std::invalid_argument);
    ASSERT_THROWS(AuditEntry(100, "sys", "", "ID-1"), std::invalid_argument);
    ASSERT_THROWS(AuditEntry(100, "sys", "ACT", ""), std::invalid_argument);

    // Exception thrown while logger is open -> RAII destructor MUST flush & close cleanly
    bool caughtSimulatedCrash = false;
    try {
        FileAuditLogger logger(logPath, false);
        ASSERT_TRUE(logger.keepsPromise());
        ASSERT_TRUE(logger.isOpen());
        ASSERT_EQ(FileAuditLogger::activeOpenLoggers(), 1);

        logger.record(AuditEntry(1700000100, "dat", "STOCK_IN", "LAP-100001", "qty=+10"));
        logger.record(AuditEntry(1700000200, "dat", "RESERVE", "ORD-0001", "pipe|sanitized"));
        ASSERT_EQ(logger.writtenCount(), 2u);

        throw std::runtime_error("Simulated mid-transaction crash");
    } catch (const std::runtime_error&) {
        caughtSimulatedCrash = true;
    }

    ASSERT_TRUE(caughtSimulatedCrash);
    ASSERT_EQ(FileAuditLogger::activeOpenLoggers(), 0);

    // Verify buffered lines were flushed to disk before handle closed
    const std::string content = readWholeFile(logPath);
    ASSERT_TRUE(content.find("1700000100|dat|STOCK_IN|LAP-100001|qty=+10") != std::string::npos);
    ASSERT_TRUE(content.find("pipe sanitized") != std::string::npos);

    // Move semantics transfer ownership without double-close or leaking activeOpenLoggers
    {
        FileAuditLogger first(logPath, true);
        ASSERT_EQ(FileAuditLogger::activeOpenLoggers(), 1);

        FileAuditLogger moved(std::move(first));
        ASSERT_TRUE(!first.isOpen());
        ASSERT_TRUE(first.keepsPromise());
        ASSERT_TRUE(moved.isOpen());
        ASSERT_EQ(FileAuditLogger::activeOpenLoggers(), 1);

        ASSERT_THROWS(first.record(AuditEntry(1700000300, "dat", "FAIL", "X")), std::logic_error);
        moved.record(AuditEntry(1700000300, "dat", "STOCK_OUT", "LAP-100001", "moved_ok"));
        moved.flush();
    }
    ASSERT_EQ(FileAuditLogger::activeOpenLoggers(), 0);
    ASSERT_TRUE(readWholeFile(logPath).find("moved_ok") != std::string::npos);
}

// 4. Test PolicyFactory config loading, polymorphic calculation, invalid configs, and OCP extension
void testPolicyFactoryAndConfigLoading() {
    PolicyFactory factory;
    ASSERT_TRUE(factory.keepsPromise());
    ASSERT_EQ(factory.registeredTypeCount(), 5u);
    ASSERT_TRUE(factory.supportsType("PERCENTAGE_DISCOUNT"));
    ASSERT_TRUE(!factory.supportsType("unknown_rule"));

    // Built-in config-driven creation (without caller knowing concrete classes)
    const std::unique_ptr<IPricingPolicy> p1 =
        factory.createFromLine("P-10,percentage_discount,percent,15");
    ASSERT_EQ(p1->policyId(), std::string("P-10"));
    ASSERT_EQ(p1->category(), PolicyCategory::Promotion);
    ASSERT_EQ(p1->calculateAmountCents(200000, 2), 30000);

    const std::unique_ptr<IPricingPolicy> p2 =
        factory.createFromLine("P-FIX,fixed_discount,amount,50000,100000");
    ASSERT_EQ(p2->calculateAmountCents(99999, 1), 0);
    ASSERT_EQ(p2->calculateAmountCents(100000, 1), 50000);

    const std::unique_ptr<IPricingPolicy> p3 =
        factory.createFromLine("P-BULK,bulk_tier_discount,min_items,5,20");
    ASSERT_EQ(p3->calculateAmountCents(500000, 4), 0);
    ASSERT_EQ(p3->calculateAmountCents(500000, 5), 100000);

    const std::unique_ptr<IPricingPolicy> s1 =
        factory.createFromLine("S-STD,flat_shipping,fee,30000");
    ASSERT_EQ(s1->category(), PolicyCategory::Shipping);
    ASSERT_EQ(s1->calculateAmountCents(100000, 1), 30000);

    const std::unique_ptr<IPricingPolicy> s2 =
        factory.createFromLine("S-FREE,free_shipping_threshold,base_fee,35000,500000");
    ASSERT_EQ(s2->calculateAmountCents(499999, 2), 35000);
    ASSERT_EQ(s2->calculateAmountCents(500000, 2), 0);

    // Invalid inputs & boundary violations
    ASSERT_THROWS(p1->calculateAmountCents(-1, 1), std::invalid_argument);
    ASSERT_THROWS(p1->calculateAmountCents(100, -1), std::invalid_argument);
    ASSERT_THROWS(factory.createFromLine(""), std::invalid_argument);
    ASSERT_THROWS(factory.createFromLine("ONLY,TWO"), std::invalid_argument);
    ASSERT_THROWS(factory.createFromLine("P-BAD,unknown_type,k,10"), std::invalid_argument);
    ASSERT_THROWS(factory.createFromLine("P-BAD,percentage_discount,percent,95"), std::invalid_argument);
    ASSERT_THROWS(factory.createFromLine("P-BAD,percentage_discount,percent,abc"), std::invalid_argument);
    ASSERT_THROWS(factory.createFromLine("S-BAD,flat_shipping,fee,-100"), std::invalid_argument);

    // Open/Closed extension: register a new policy type at runtime without modifying PolicyFactory
    factory.registerPolicyType("vip_zero_shipping", [](const PolicyConfigRecord& cfg) {
        return std::make_unique<domain::FlatShippingPolicy>(cfg.policyId, 0);
    });
    ASSERT_TRUE(factory.supportsType("vip_zero_shipping"));
    const std::unique_ptr<IPricingPolicy> vipShip =
        factory.createFromLine("S-VIP,vip_zero_shipping,tier,gold");
    ASSERT_EQ(vipShip->calculateAmountCents(10000, 1), 0);

    // Smoke-check real SystemClock returns positive epoch timestamp
    SystemClock clock;
    ASSERT_TRUE(clock.nowEpochSeconds() > 1700000000);
}

}  // namespace

int main() {
    testCsvStorageRoundTrip();
    testCsvStorageRaiiOnExceptions();
    testFileAuditLoggerRaii();
    testPolicyFactoryAndConfigLoading();

    std::cout << "[Dat OOP RAII & PolicyFactory Tests] Passed: " << gPassed
              << ", Failed: " << gFailed << "\n";
    return gFailed == 0 ? 0 : 1;
}
