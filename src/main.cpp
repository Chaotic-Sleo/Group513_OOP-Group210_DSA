#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "domain/Inventory.hpp"
#include "domain/Money.hpp"
#include "domain/Observers.hpp"
#include "domain/Order.hpp"
#include "domain/OrderService.hpp"
#include "domain/PolicyFactory.hpp"
#include "domain/PricingPolicies.hpp"
#include "domain/Product.hpp"
#include "domain/Quantity.hpp"
#include "domain/ReportExporter.hpp"
#include "domain/Sku.hpp"
#include "domain/UndoCommand.hpp"
#include "domain/ports/INotifier.hpp"
#include "dsa/CircularBuffer.hpp"
#include "dsa/Trie.hpp"
#include "dsa/adapters/DualStackCommandHistory.hpp"
#include "dsa/adapters/HashSkuFrequencyCounter.hpp"
#include "dsa/adapters/OrderDispatchHeapAdapter.hpp"
#include "dsa/adapters/ProductHashIndex.hpp"
#include "dsa/adapters/SortedRangeAdapters.hpp"
#include "infrastructure/FileAuditLogger.hpp"
#include "infrastructure/SystemClock.hpp"

namespace {

class ConsoleNotifier final : public domain::ports::INotifier {
public:
    void send(const std::string& recipient, const std::string& message) override {
        std::cout << "  [Notify -> " << recipient << "] " << message << "\n";
    }
};

}  // namespace

int main() {
    std::cout << "=== Unified E-Commerce Inventory & Order Engine (OOP + DSA Capstone) ===\n";

    std::error_code fsErr;
    std::filesystem::create_directories("artifacts/logs", fsErr);

    // 1. Infrastructure & Policies (Dat: SystemClock, FileAuditLogger RAII, PolicyFactory, CircularBuffer)
    infrastructure::SystemClock clock;
    infrastructure::FileAuditLogger auditLogger("artifacts/logs/ecommerce_app_audit.log");
    domain::PolicyFactory policyFactory;
    domain::registerExtendedPolicies(policyFactory);  // [Han integration]: MC3 policies
    auto promoPolicy = policyFactory.createFromLine("PROMO-CAP,capped_percentage_promo,percent,10,3000000");
    auto shippingPolicy = policyFactory.createFromLine(
        "SHIP-THRESHOLD,free_shipping_threshold,base_fee,30000,10000000");
    dsa::CircularBuffer<std::string> stockMovementWindow(8);

    // 2. Inventory & Hash Indexing (Duoc: Inventory + ProductHashIndex + HashSkuFrequencyCounter)
    domain::Inventory inventory(std::make_unique<dsa::adapters::ProductHashIndex>(32));
    dsa::adapters::HashSkuFrequencyCounter dedupCounter;
    const auto batchReport = inventory.importBatch(
        {
            {"LAPTOP-PRO16", "Laptop Pro 16\"", 25000000, "VND", 6},
            {"LAPTOP-AIR14", "Laptop Air 14\"", 18000000, "VND", 10},
            {"MOUSE-MX3", "Wireless Mouse MX3", 2200000, "VND", 20},
            {"LAPTOP-PRO16", "Duplicate SKU", 25000000, "VND", 2},
        },
        dedupCounter);

    // 3. Prefix Search & Observers (Long: Trie Top-K + EventDispatcher + Observers)
    dsa::Trie skuTrie;
    skuTrie.insert("LAPTOP-PRO16");
    skuTrie.insert("LAPTOP-AIR14");
    skuTrie.insert("MOUSE-MX3");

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

    // SR1: Admin restocks LAPTOP-PRO16 (+2) via DualStack Undo/Redo history
    adminHistory.executeAndPush(
        std::make_unique<domain::StockIntakeCommand>(inventory, domain::Sku("LAPTOP-PRO16"), domain::Quantity(2)));
    stockMovementWindow.pushOverwrite("RESTOCK LAPTOP-PRO16 +2");

    // MC2 + MC3 + MC2a: Create 2 Draft orders, confirm payment, update priority in IndexedHeap, dispatch & ship
    const domain::Order& ordA = orderService.createDraftOrder(
        "ORD-1001", "CUST-ALPHA", 5, {{"LAPTOP-PRO16", 3}}, promoPolicy.get(), shippingPolicy.get());
    orderService.createDraftOrder(
        "ORD-1002", "CUST-BETA", 9, {{"MOUSE-MX3", 2}}, promoPolicy.get(), shippingPolicy.get());

    orderService.confirmPayment("ORD-1001");
    orderService.confirmPayment("ORD-1002");
    orderService.updateOrderPriority("ORD-1001", 20);  // Escalate ORD-1001 above ORD-1002

    const std::string urgentOrderId = orderService.dispatchNextOrder();
    orderService.packOrder(urgentOrderId);
    orderService.shipOrder(urgentOrderId);
    stockMovementWindow.pushOverwrite("SHIP " + urgentOrderId);

    const auto& laptopAfterShip = inventory.requireProduct(domain::Sku("LAPTOP-PRO16"));
    if (laptopAfterShip.availableStock().value() <= lowStockObserver.threshold()) {
        eventDispatcher.notifyLowStock(domain::ports::LowStockEvent(
            laptopAfterShip.sku().value(),
            static_cast<int>(laptopAfterShip.availableStock().value()),
            lowStockObserver.threshold()));
    }
    orderService.deliverOrder(urgentOrderId);

    // 5. Range Analytics & Multi-Format Reporting (Han: MC2b + SR3)
    dsa::adapters::SortedProductPriceIndex priceRangeIndex;
    priceRangeIndex.bulkLoad({
        {"LAPTOP-PRO16", "Laptop Pro 16\"", 25000000, static_cast<int>(laptopAfterShip.availableStock().value())},
        {"LAPTOP-AIR14", "Laptop Air 14\"", 18000000, 10},
        {"MOUSE-MX3", "Wireless Mouse MX3", 2200000, 20},
    });
    const auto midPriceItems = priceRangeIndex.queryByPriceRange(2000000, 20000000);

    dsa::adapters::PrefixSumRevenueAdapter revenueQuery;
    revenueQuery.build({
        {ordA.createdAtEpoch(), ordA.finalTotalCents()},
        {ordA.createdAtEpoch() + 86400, 4400000},
    });
    domain::ReportRequest reportReq;
    reportReq.reportTitle = "Unified Capstone Operations Report";
    reportReq.periodStartEpoch = ordA.createdAtEpoch();
    reportReq.periodEndEpoch = ordA.createdAtEpoch() + 86400;
    reportReq.inventoryItems = midPriceItems;
    reportReq.orders = {
        {ordA.orderId(), ordA.createdAtEpoch(), ordA.finalTotalCents(), ordA.status()},
    };
    domain::PlainTextReportExporter reportExporter;
    const std::string reportText = reportExporter.exportReport(reportReq, &revenueQuery);
    const std::int64_t periodRevenue =
        revenueQuery.queryTotalRevenue(reportReq.periodStartEpoch, reportReq.periodEndEpoch);

    const auto suggestions = skuTrie.suggestTopK("LAP", 5);
    std::cout << "[Summary]\n"
              << "  Batch Accepted / Duplicates : " << batchReport.acceptedCount << " / " << batchReport.duplicateCount << "\n"
              << "  Trie Prefix 'LAP' Matches   : " << suggestions.size() << "\n"
              << "  Dispatched First (MC2a Heap): " << urgentOrderId << " (Total: " << ordA.finalTotalCents() << " VND)\n"
              << "  LAPTOP-PRO16 Available/Phys : " << laptopAfterShip.availableStock().value()
              << " / " << laptopAfterShip.physicalStock().value() << "\n"
              << "  Recent Movements Window     : " << stockMovementWindow.size() << "\n"
              << "  Admin Undo Stack Depth      : " << adminHistory.undoCount() << "\n"
              << "  Price Range [2M..20M] Hits  : " << midPriceItems.size() << "\n"
              << "  PrefixSum Period Revenue    : " << periodRevenue << " VND\n"
              << "  Report Format Exported      : " << reportExporter.formatName()
              << " (" << reportText.size() << " bytes)\n";

    auditLogger.flush();
    return 0;
}
