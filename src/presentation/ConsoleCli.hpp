#ifndef PRESENTATION_CONSOLE_CLI_HPP
#define PRESENTATION_CONSOLE_CLI_HPP

#include <iosfwd>
#include <string>
#include <vector>

#include "domain/Inventory.hpp"
#include "domain/Observers.hpp"
#include "domain/OrderService.hpp"
#include "domain/ports/IAuditLogger.hpp"
#include "domain/ports/ICommandHistory.hpp"
#include "domain/ports/IOrderDispatchIndex.hpp"
#include "domain/ports/IPersistence.hpp"
#include "domain/ports/IPricingPolicy.hpp"
#include "dsa/CircularBuffer.hpp"
#include "dsa/Trie.hpp"
#include "dsa/adapters/SortedRangeAdapters.hpp"

namespace presentation {

// Non-owning wiring bundle injected by the Composition Root (src/main.cpp).
// Presentation strictly performs I/O formatting and delegation — ZERO business invariants or DSA logic.
struct AppContext {
    domain::Inventory& inventory;
    domain::OrderService& orderService;
    domain::ports::ICommandHistory& adminHistory;
    domain::ports::IOrderDispatchIndex& dispatchIndex;
    dsa::Trie& skuTrie;
    dsa::CircularBuffer<std::string>& movementWindow;
    dsa::adapters::SortedProductPriceIndex& priceRangeIndex;
    dsa::adapters::PrefixSumRevenueAdapter& revenueQuery;
    domain::ports::IPersistence& persistence;
    domain::ports::IAuditLogger& auditLogger;
    domain::EventDispatcher& eventDispatcher;
    domain::LowStockAlertObserver& lowStockObserver;
    const domain::ports::IPricingPolicy* promoPolicy = nullptr;
    const domain::ports::IPricingPolicy* shippingPolicy = nullptr;
    std::vector<domain::ports::PolicyConfigRecord> policyConfigs;
    int (*activePersistenceHandles)() = nullptr;
};

class ConsoleCli {
public:
    explicit ConsoleCli(AppContext context);

    // Runs the full scripted 5-member end-to-end walkthrough (default / --demo).
    int runDemoScenario(std::ostream& out);

    // Runs the interactive defense demo menu (--interactive).
    int runInteractiveMenu(std::istream& in, std::ostream& out);

private:
    struct SeedOutcome {
        domain::BatchImportReport batchReport;
        std::string dispatchedOrderId;
        std::int64_t ordACreatedAt = 0;
        std::int64_t ordAFinalTotal = 0;
        std::size_t midPriceHitCount = 0;
        std::int64_t periodRevenue = 0;
        std::string reportFormat;
        std::size_t reportBytes = 0;
        std::size_t savedProducts = 0;
        std::size_t reloadedProducts = 0;
        std::size_t reloadedOrders = 0;
        std::size_t reloadedPolicies = 0;
    };

    SeedOutcome seedBaselineAndRunWorkflow(std::ostream& out);
    void syncPriceIndexFromCatalog();
    void saveAndVerifySnapshot(std::ostream& out,
                               std::size_t& reloadedProducts,
                               std::size_t& reloadedOrders,
                               std::size_t& reloadedPolicies);
    void demoInvariantViolation(std::ostream& out);
    static bool readLineTrimmed(std::istream& in, std::string& outLine);
    static bool parseInt64Strict(const std::string& text, std::int64_t& value);

    AppContext ctx_;
    std::vector<std::string> catalogSkus_;
    std::vector<std::string> trackedOrderIds_;
    std::int64_t reportStartEpoch_ = 0;
    std::int64_t reportEndEpoch_ = 0;
    bool seeded_ = false;
};

}  // namespace presentation

#endif  // PRESENTATION_CONSOLE_CLI_HPP
