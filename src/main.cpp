#include <iostream>
#include <memory>
#include <string>

#include "domain/Order.hpp"
#include "domain/OrderService.hpp"
#include "domain/UndoCommand.hpp"
#include "domain/ports/IAuditLogger.hpp"
#include "domain/ports/IClock.hpp"
#include "domain/ports/IInventoryPort.hpp"
#include "domain/ports/IOrderEventListener.hpp"
#include "domain/ports/IPricingPolicy.hpp"
#include "dsa/adapters/DualStackCommandHistory.hpp"
#include "dsa/adapters/OrderDispatchHeapAdapter.hpp"

// Lightweight inline adapters for standalone Composition Root demonstration (feat/hao_pre).
#include "../tests/fakes/HaoStandaloneFakes.hpp"

int main() {
    tests::fakes::FakeClock clock(1700000000);
    tests::fakes::SpyAuditLogger audit;
    tests::fakes::SpyOrderListener listener;
    tests::fakes::FakeInventory inventory;
    inventory.seedItem("LAPTOP-01", 15000000, 10);
    inventory.seedItem("MOUSE-02", 450000, 25);

    tests::fakes::FlatDiscountPromoPolicy promo("VIP-500K", 500000);
    tests::fakes::FlatShippingPolicy ship("STD-30K", 30000);

    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    dsa::adapters::DualStackCommandHistory history;
    domain::OrderService orderService(inventory, dispatchIndex, clock, audit, &listener, 900);

    // 1. Admin command via SR1 DualStack history
    history.executeAndPush(std::make_unique<domain::StockIntakeCommand>(inventory, "LAPTOP-01", 5));

    // 2. Customer creates Draft order (atomic hold + separate promo/shipping)
    const domain::Order& order = orderService.createDraftOrder(
        "ORD-1001", "CUST-VIP", 10, {{"LAPTOP-01", 2}, {"MOUSE-02", 1}}, &promo, &ship);

    // 3. Payment confirmation before 15-min TTL -> enqueue into IndexedHeap (MC2a)
    orderService.confirmPayment("ORD-1001");
    orderService.updateOrderPriority("ORD-1001", 20);
    const std::string nextDispatch = orderService.dispatchNextOrder();

    orderService.packOrder(nextDispatch);
    orderService.shipOrder(nextDispatch);
    orderService.deliverOrder(nextDispatch);

    std::cout << "[Hao Standalone Demo]\n"
              << "  Dispatched Order : " << nextDispatch << "\n"
              << "  Final Total (VND): " << order.finalTotalCents() << "\n"
              << "  LAPTOP-01 Stock  : " << inventory.availableStock("LAPTOP-01") << "\n"
              << "  Audit Entries    : " << audit.entries().size() << "\n"
              << "  Order Events     : " << listener.events().size() << "\n";
    return 0;
}
