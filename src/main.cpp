#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "domain/Inventory.hpp"
#include "domain/Observers.hpp"
#include "domain/OrderService.hpp"
#include "domain/PolicyFactory.hpp"
#include "domain/PricingPolicies.hpp"
#include "domain/ports/INotifier.hpp"
#include "domain/ports/IPersistence.hpp"
#include "dsa/CircularBuffer.hpp"
#include "dsa/Trie.hpp"
#include "dsa/adapters/DualStackCommandHistory.hpp"
#include "dsa/adapters/OrderDispatchHeapAdapter.hpp"
#include "dsa/adapters/ProductHashIndex.hpp"
#include "dsa/adapters/SortedRangeAdapters.hpp"
#include "infrastructure/CsvStorage.hpp"
#include "infrastructure/FileAuditLogger.hpp"
#include "infrastructure/SystemClock.hpp"
#include "presentation/ConsoleCli.hpp"

namespace {

class ConsoleNotifier final : public domain::ports::INotifier {
public:
    void send(const std::string& recipient, const std::string& message) override {
        std::cout << "  [Notify -> " << recipient << "] " << message << "\n";
    }
};

}  // namespace

// Composition Root: The ONLY place wiring concrete Domain, DSA, Infrastructure, and Presentation layers.
int main(int argc, char* argv[]) {
    std::error_code fsErr;
    std::filesystem::create_directories("artifacts/logs", fsErr);
    std::filesystem::create_directories("artifacts/data", fsErr);

    // 1. Infrastructure & Policies (Dat: SystemClock, FileAuditLogger RAII, CsvStorage RAII, PolicyFactory, CircularBuffer)
    infrastructure::SystemClock clock;
    infrastructure::FileAuditLogger auditLogger("artifacts/logs/ecommerce_app_audit.log");
    infrastructure::CsvStorage csvStorage(
        "artifacts/data/products.csv",
        "artifacts/data/orders.csv",
        "artifacts/data/policies.csv");

    domain::PolicyFactory policyFactory;
    domain::registerExtendedPolicies(policyFactory);  // [Han integration]: MC3 policies
    const std::vector<domain::ports::PolicyConfigRecord> policyConfigs = {
        {"PROMO-CAP", "capped_percentage_promo", "percent", "10", "3000000"},
        {"SHIP-THRESHOLD", "free_shipping_threshold", "base_fee", "30000", "10000000"},
    };
    auto promoPolicy = policyFactory.create(policyConfigs[0]);
    auto shippingPolicy = policyFactory.create(policyConfigs[1]);
    dsa::CircularBuffer<std::string> stockMovementWindow(8);

    // 2. Inventory & Hash Indexing (Duoc: Inventory + ProductHashIndex)
    domain::Inventory inventory(std::make_unique<dsa::adapters::ProductHashIndex>(32));

    // 3. Prefix Search & Observers (Long: Trie Top-K + EventDispatcher + Observers)
    dsa::Trie skuTrie;
    ConsoleNotifier consoleNotifier;
    domain::LowStockAlertObserver lowStockObserver(consoleNotifier, "PROCUREMENT", 5);
    domain::OrderLogObserver orderObserver(consoleNotifier, "DISPATCH-OPS", true);
    domain::EventDispatcher eventDispatcher;
    eventDispatcher.addInventoryObserver(lowStockObserver);
    eventDispatcher.addOrderListener(orderObserver);

    // 4. Order Lifecycle, Priority Dispatch & Admin Undo/Redo (Hao: OrderService + IndexedHeap + DualStack)
    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    dsa::adapters::DualStackCommandHistory adminHistory;
    domain::OrderService orderService(inventory, dispatchIndex, clock, auditLogger, &orderObserver, 900);

    // 5. Range Analytics & Revenue Prefix Sum (Han: MC2b + SR3)
    dsa::adapters::SortedProductPriceIndex priceRangeIndex;
    dsa::adapters::PrefixSumRevenueAdapter revenueQuery;

    // 6. Presentation Layer (CLI Demo & Interactive Defense Menu)
    presentation::AppContext context{
        inventory,
        orderService,
        adminHistory,
        dispatchIndex,
        skuTrie,
        stockMovementWindow,
        priceRangeIndex,
        revenueQuery,
        csvStorage,
        auditLogger,
        eventDispatcher,
        lowStockObserver,
        promoPolicy.get(),
        shippingPolicy.get(),
        policyConfigs,
        &infrastructure::CsvStorage::activeOpenHandles,
    };

    presentation::ConsoleCli cli(std::move(context));
    if (argc > 1 && std::string(argv[1]) == "--interactive") {
        return cli.runInteractiveMenu(std::cin, std::cout);
    }
    return cli.runDemoScenario(std::cout);
}
