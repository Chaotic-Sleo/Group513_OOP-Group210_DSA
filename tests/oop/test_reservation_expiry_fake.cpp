#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "domain/PolicyFactory.hpp"
#include "domain/ports/IAuditLogger.hpp"
#include "domain/ports/IClock.hpp"
#include "domain/ports/IPersistence.hpp"
#include "fakes/FakeClock.hpp"
#include "fakes/InMemoryStorage.hpp"
#include "fakes/SpyLogger.hpp"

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
using domain::ports::IAuditLogger;
using domain::ports::IClock;
using domain::ports::IPersistence;
using domain::ports::IPricingPolicy;
using domain::ports::PolicyCategory;
using domain::ports::PolicyConfigRecord;
using domain::ports::ProductRecord;
using tests::fakes::FakeClock;
using tests::fakes::InMemoryStorage;
using tests::fakes::SpyLogger;

enum class HoldState {
    Active,
    Committed,
    Expired
};

struct StockHold {
    std::string holdId;
    std::string sku;
    int quantity = 0;
    std::int64_t createdAtEpoch = 0;
    std::int64_t expiresAtEpoch = 0;
    HoldState state = HoldState::Active;
};

// Collaborator under test using pure Constructor Dependency Injection:
// depends ONLY on IClock, IPersistence, and IAuditLogger (zero disk/system I/O).
class ReservationExpiryHarness {
public:
    static constexpr std::int64_t kDefaultHoldTtlSeconds = 15 * 60;  // 15 minutes = 900s

    ReservationExpiryHarness(IClock& clock, IPersistence& storage, IAuditLogger& logger)
        : clock_(clock), storage_(storage), logger_(logger) {
        products_ = storage_.loadProducts();
    }

    void createHold(const std::string& holdId, const std::string& sku, int qty) {
        if (holdId.empty() || sku.empty() || qty <= 0) {
            throw std::invalid_argument("Invalid reservation parameters");
        }
        ProductRecord* product = findProduct(sku);
        if (product == nullptr) {
            throw std::invalid_argument("SKU not found: " + sku);
        }
        const int available = product->physicalStock - product->reservedStock;
        if (qty > available) {
            throw std::runtime_error("Insufficient available stock");
        }

        const std::int64_t now = clock_.nowEpochSeconds();
        // Prepare snapshot for strong exception safety if persistence/logger fails
        const std::vector<ProductRecord> backupProducts = products_;

        product->reservedStock += qty;
        try {
            storage_.saveProducts(products_);
            logger_.record(AuditEntry(now, "ReservationService", "RESERVE_CREATE", holdId,
                                      sku + " qty=" + std::to_string(qty)));
        } catch (...) {
            products_ = backupProducts;
            throw;
        }

        holds_.push_back({holdId, sku, qty, now, now + kDefaultHoldTtlSeconds, HoldState::Active});
    }

    int sweepExpired() {
        const std::int64_t now = clock_.nowEpochSeconds();
        int expiredCount = 0;
        const std::vector<ProductRecord> backupProducts = products_;
        const std::vector<StockHold> backupHolds = holds_;

        std::vector<AuditEntry> pendingLogs;
        for (auto& hold : holds_) {
            if (hold.state == HoldState::Active && now >= hold.expiresAtEpoch) {
                ProductRecord* product = findProduct(hold.sku);
                if (product != nullptr) {
                    product->reservedStock -= hold.quantity;
                }
                hold.state = HoldState::Expired;
                ++expiredCount;
                pendingLogs.emplace_back(now, "ReservationService", "RESERVE_EXPIRE", hold.holdId,
                                         "released " + hold.sku + " qty=" + std::to_string(hold.quantity));
            }
        }

        if (expiredCount > 0) {
            try {
                storage_.saveProducts(products_);
                for (const auto& entry : pendingLogs) {
                    logger_.record(entry);
                }
                logger_.flush();
            } catch (...) {
                products_ = backupProducts;
                holds_ = backupHolds;
                throw;
            }
        }
        return expiredCount;
    }

    int availableStock(const std::string& sku) const {
        for (const auto& p : products_) {
            if (p.sku == sku) {
                return p.physicalStock - p.reservedStock;
            }
        }
        throw std::invalid_argument("Unknown SKU: " + sku);
    }

    HoldState holdState(const std::string& holdId) const {
        for (const auto& h : holds_) {
            if (h.holdId == holdId) {
                return h.state;
            }
        }
        throw std::invalid_argument("Unknown holdId: " + holdId);
    }

private:
    ProductRecord* findProduct(const std::string& sku) {
        for (auto& p : products_) {
            if (p.sku == sku) {
                return &p;
            }
        }
        return nullptr;
    }

    IClock& clock_;
    IPersistence& storage_;
    IAuditLogger& logger_;
    std::vector<ProductRecord> products_;
    std::vector<StockHold> holds_;
};

// 1. Test deterministic 15-minute reservation expiry using FakeClock + InMemoryStorage + SpyLogger
void testFifteenMinuteReservationExpiry() {
    FakeClock clock(1000);
    InMemoryStorage storage;
    SpyLogger spy;

    storage.seedProducts({
        {"LAP-100001", "Laptop Pro", 25000000, "VND", 10, 0}
    });

    ReservationExpiryHarness service(clock, storage, spy);
    ASSERT_EQ(storage.loadCallCount(), 1u);
    ASSERT_EQ(service.availableStock("LAP-100001"), 10);

    // Reserve 4 units at t = 1000 (expires at t = 1900)
    service.createHold("HOLD-01", "LAP-100001", 4);
    ASSERT_EQ(service.availableStock("LAP-100001"), 6);
    ASSERT_EQ(storage.storedProducts()[0].reservedStock, 4);
    ASSERT_EQ(spy.entryCount(), 1u);
    ASSERT_EQ(spy.lastEntry().timestampEpoch(), 1000);
    ASSERT_EQ(spy.lastEntry().action(), std::string("RESERVE_CREATE"));

    // Boundary 1: 14 minutes 59 seconds later (t = 1899) -> MUST NOT expire yet
    clock.advanceSeconds(15 * 60 - 1);
    ASSERT_EQ(clock.nowEpochSeconds(), 1899);
    ASSERT_EQ(service.sweepExpired(), 0);
    ASSERT_EQ(service.availableStock("LAP-100001"), 6);
    ASSERT_EQ(service.holdState("HOLD-01"), HoldState::Active);

    // Boundary 2: 1 second later (t = 1900 = exact 15m mark) -> MUST expire & release stock
    clock.advanceSeconds(1);
    ASSERT_EQ(clock.nowEpochSeconds(), 1900);
    ASSERT_EQ(service.sweepExpired(), 1);
    ASSERT_EQ(service.availableStock("LAP-100001"), 10);
    ASSERT_EQ(storage.storedProducts()[0].reservedStock, 0);
    ASSERT_EQ(service.holdState("HOLD-01"), HoldState::Expired);
    ASSERT_EQ(spy.entryCount(), 2u);
    ASSERT_EQ(spy.lastEntry().timestampEpoch(), 1900);
    ASSERT_EQ(spy.lastEntry().action(), std::string("RESERVE_EXPIRE"));
    ASSERT_EQ(spy.flushCount(), 1u);

    // Idempotency: sweeping again at t = 2500 does not double-release
    clock.advanceMinutes(10);
    ASSERT_EQ(service.sweepExpired(), 0);
    ASSERT_EQ(service.availableStock("LAP-100001"), 10);
    ASSERT_EQ(spy.entryCount(), 2u);
}

// 2. Test fault injection in InMemoryStorage & SpyLogger preserves invariants (strong exception safety)
void testFaultInjectionWithFakes() {
    FakeClock clock(5000);
    InMemoryStorage storage;
    SpyLogger spy;

    storage.seedProducts({
        {"MOU-200001", "Gaming Mouse", 800000, "VND", 5, 0}
    });

    ReservationExpiryHarness service(clock, storage, spy);

    // Storage failure during createHold -> in-memory stock rolls back cleanly
    storage.setFailOnSave(true);
    ASSERT_THROWS(service.createHold("HOLD-FAIL", "MOU-200001", 3), std::runtime_error);
    ASSERT_EQ(service.availableStock("MOU-200001"), 5);
    ASSERT_EQ(spy.entryCount(), 0u);

    // Recover storage, succeed createHold
    storage.setFailOnSave(false);
    service.createHold("HOLD-OK", "MOU-200001", 3);
    ASSERT_EQ(service.availableStock("MOU-200001"), 2);

    // Reject over-reservation
    ASSERT_THROWS(service.createHold("HOLD-OVER", "MOU-200001", 3), std::runtime_error);
    ASSERT_EQ(service.availableStock("MOU-200001"), 2);

    // Logger failure during sweepExpired -> state rolls back so sweep can be retried safely
    clock.advanceMinutes(15);
    spy.setShouldFail(true);
    ASSERT_THROWS(service.sweepExpired(), std::runtime_error);
    ASSERT_EQ(service.holdState("HOLD-OK"), HoldState::Active);
    ASSERT_EQ(service.availableStock("MOU-200001"), 2);

    // Recover logger -> retry succeeds cleanly
    spy.setShouldFail(false);
    ASSERT_EQ(service.sweepExpired(), 1);
    ASSERT_EQ(service.holdState("HOLD-OK"), HoldState::Expired);
    ASSERT_EQ(service.availableStock("MOU-200001"), 5);
    ASSERT_TRUE(spy.containsAction("RESERVE_EXPIRE"));

    // FakeClock rejects negative time travel
    ASSERT_THROWS(clock.advanceSeconds(-5), std::invalid_argument);
    ASSERT_THROWS(clock.advanceMinutes(-1), std::invalid_argument);
    ASSERT_THROWS(clock.setEpochSeconds(-10), std::invalid_argument);
}

// 3. Test loading policy configs from InMemoryStorage into PolicyFactory (end-to-end SR5 DI)
void testPolicyConfigLoadedFromFakeStorage() {
    InMemoryStorage storage;
    storage.seedPolicies({
        {"PROMO-SUMMER", "percentage_discount", "percent", "10", ""},
        {"SHIP-EXPRESS", "free_shipping_threshold", "base_fee", "40000", "1000000"}
    });

    PolicyFactory factory;
    const std::vector<PolicyConfigRecord> loaded = storage.loadPolicyConfigs();
    const std::vector<std::unique_ptr<IPricingPolicy>> policies = factory.createAll(loaded);

    ASSERT_EQ(policies.size(), 2u);
    const std::int64_t subtotal = 800000;
    std::int64_t totalDiscount = 0;
    std::int64_t totalShipping = 0;
    for (const auto& policy : policies) {
        if (policy->category() == PolicyCategory::Promotion) {
            totalDiscount += policy->calculateAmountCents(subtotal, 3);
        } else {
            totalShipping += policy->calculateAmountCents(subtotal, 3);
        }
    }
    ASSERT_EQ(totalDiscount, 80000);   // 10% of 800,000
    ASSERT_EQ(totalShipping, 40000);   // 800,000 < 1,000,000 threshold
}

}  // namespace

int main() {
    testFifteenMinuteReservationExpiry();
    testFaultInjectionWithFakes();
    testPolicyConfigLoadedFromFakeStorage();

    std::cout << "[Dat OOP FakeClock & Fakes Tests] Passed: " << gPassed
              << ", Failed: " << gFailed << "\n";
    return gFailed == 0 ? 0 : 1;
}
