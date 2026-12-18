#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "domain/Order.hpp"
#include "domain/OrderService.hpp"
#include "domain/StockReservation.hpp"
#include "domain/UndoCommand.hpp"
#include "dsa/adapters/DualStackCommandHistory.hpp"
#include "dsa/adapters/OrderDispatchHeapAdapter.hpp"
#include "fakes/HaoStandaloneFakes.hpp"

using domain::Order;
using domain::OrderItemRequest;
using domain::OrderPriorityChangeCommand;
using domain::OrderService;
using domain::PriceChangeCommand;
using domain::ReservationState;
using domain::StockIntakeCommand;
using domain::StockReservation;
using domain::ports::OrderStatus;

namespace {

template <typename Fn>
void expectThrows(Fn&& fn) {
    bool threw = false;
    try {
        fn();
    } catch (const std::exception&) {
        threw = true;
    }
    assert(threw);
}

void testPricingSplitAndAtomicDraftReservation() {
    tests::fakes::FakeInventory inv;
    inv.seedItem("SKU-A", 100000, 10);
    inv.seedItem("SKU-B", 50000, 2);

    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    tests::fakes::FakeClock clock(1700000000);
    tests::fakes::SpyAuditLogger audit;
    tests::fakes::SpyOrderListener listener;
    OrderService service(inv, dispatchIndex, clock, audit, &listener, 900);

    // Atomic rollback: SKU-A succeeds in validation, SKU-B lacks stock -> nothing reserved.
    expectThrows([&]() {
        service.createDraftOrder("ORD-FAIL",
                                 "CUST-1",
                                 5,
                                 {{"SKU-A", 3}, {"SKU-B", 5}});
    });
    assert(inv.availableStock("SKU-A") == 10);
    assert(inv.reservedStock("SKU-A") == 0);
    assert(inv.availableStock("SKU-B") == 2);
    assert(service.orderCount() == 0);
    assert(service.reservationCount() == 0);

    // Promo exceeds item subtotal -> floored to 0, then Shipping >= 0 added separately.
    tests::fakes::FlatDiscountPromoPolicy bigPromo("PROMO-BIG", 500000);
    tests::fakes::FlatShippingPolicy shipFee("SHIP-STD", 30000);

    const Order& ord = service.createDraftOrder("ORD-1",
                                                "CUST-1",
                                                5,
                                                {{"SKU-A", 2}},
                                                &bigPromo,
                                                &shipFee);
    assert(ord.rawSubtotalCents() == 200000);
    assert(ord.discountCents() == 200000);
    assert(ord.shippingFeeCents() == 30000);
    assert(ord.finalTotalCents() == 30000);
    assert(inv.physicalStock("SKU-A") == 10);
    assert(inv.reservedStock("SKU-A") == 2);
    assert(inv.availableStock("SKU-A") == 8);
    assert(dispatchIndex.empty());
    assert(audit.countAction("RESERVATION_CREATED") == 1);
}

void testHoldTtlExpiryAndLatePaymentRejection() {
    tests::fakes::FakeInventory inv;
    inv.seedItem("SKU-X", 25000, 5);
    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    tests::fakes::FakeClock clock(1000);
    tests::fakes::SpyAuditLogger audit;
    tests::fakes::SpyOrderListener listener;
    OrderService service(inv, dispatchIndex, clock, audit, &listener, 900);

    service.createDraftOrder("ORD-EXP", "CUST-2", 4, {{"SKU-X", 3}});
    assert(inv.availableStock("SKU-X") == 2);
    assert(inv.reservedStock("SKU-X") == 3);

    // Advance clock past 15-minute (900s) hold TTL.
    clock.advanceSeconds(901);

    expectThrows([&]() { service.confirmPayment("ORD-EXP"); });
    const Order& ord = service.requireOrder("ORD-EXP");
    assert(ord.status() == OrderStatus::Expired);
    assert(inv.physicalStock("SKU-X") == 5);
    assert(inv.reservedStock("SKU-X") == 0);
    assert(inv.availableStock("SKU-X") == 5);
    assert(audit.countAction("RESERVATION_EXPIRED") == 1);

    // Sweep expired orders in batch
    service.createDraftOrder("ORD-SWEEP", "CUST-3", 2, {{"SKU-X", 2}});
    assert(inv.availableStock("SKU-X") == 3);
    clock.advanceSeconds(901);
    const std::size_t expiredCount = service.sweepExpiredReservations();
    assert(expiredCount == 1);
    assert(service.requireOrder("ORD-SWEEP").status() == OrderStatus::Expired);
    assert(inv.availableStock("SKU-X") == 5);

    // Double transition rejection on terminal reservation
    auto resList = service.reservationsForOrder("ORD-EXP");
    assert(resList.size() == 1);
    assert(resList[0]->state() == ReservationState::Expired);
}

void testShipmentDeductionFailedDeliveryReturnAndPriorityDispatch() {
    tests::fakes::FakeInventory inv;
    inv.seedItem("SKU-1", 10000, 10);
    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    tests::fakes::FakeClock clock(2000);
    tests::fakes::SpyAuditLogger audit;
    tests::fakes::SpyOrderListener listener;

    {
        OrderService service(inv, dispatchIndex, clock, audit, &listener, 900);
        service.createDraftOrder("ORD-LOW", "C1", 2, {{"SKU-1", 2}});
        clock.advanceSeconds(1);
        service.createDraftOrder("ORD-HIGH", "C2", 8, {{"SKU-1", 3}});
        clock.advanceSeconds(1);
        service.createDraftOrder("ORD-TIE", "C3", 8, {{"SKU-1", 1}});

        service.confirmPayment("ORD-LOW");
        service.confirmPayment("ORD-HIGH");
        service.confirmPayment("ORD-TIE");

        // Update priority dynamically in O(log N) indexed heap
        service.updateOrderPriority("ORD-LOW", 15);
        assert(service.dispatchNextOrder() == "ORD-LOW");
        assert(service.dispatchNextOrder() == "ORD-HIGH");  // Same priority 8, earlier createdAtEpoch
        assert(service.dispatchNextOrder() == "ORD-TIE");

        // Ship ORD-HIGH: physical stock actually deducted on Shipped
        service.packOrder("ORD-HIGH");
        assert(inv.physicalStock("SKU-1") == 10);
        service.shipOrder("ORD-HIGH");
        assert(inv.physicalStock("SKU-1") == 7);
        assert(inv.reservedStock("SKU-1") == 3);  // Held by ORD-LOW (2) + ORD-TIE (1)
        assert(audit.countAction("RESERVATION_COMMITTED") == 1);

        // Return failed delivery -> physical stock restored
        service.returnFailedDelivery("ORD-HIGH");
        assert(service.requireOrder("ORD-HIGH").status() == OrderStatus::Cancelled);
        assert(inv.physicalStock("SKU-1") == 10);
        assert(inv.availableStock("SKU-1") == 7);

        // Cancel ORD-LOW before shipment -> reservation released once
        service.cancelOrder("ORD-LOW");
        assert(inv.reservedStock("SKU-1") == 1);
        expectThrows([&]() { service.cancelOrder("ORD-LOW"); });  // No double release!
        assert(inv.reservedStock("SKU-1") == 1);
    }

    // MC2 destructor audit logging check when OrderService exits scope
    assert(audit.countAction("RESERVATION_DESTROYED") == 3);
}

void testSr1UndoRedoAndSafeInvariantRejection() {
    tests::fakes::FakeInventory inv;
    inv.seedItem("SKU-R", 50000, 10);
    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    tests::fakes::FakeClock clock(5000);
    tests::fakes::SpyAuditLogger audit;
    OrderService service(inv, dispatchIndex, clock, audit, nullptr, 900);
    dsa::adapters::DualStackCommandHistory history;

    // 1. Restock +5 -> physical=15, then reserve 12 -> available=3
    history.executeAndPush(std::make_unique<StockIntakeCommand>(inv, "SKU-R", 5));
    assert(inv.physicalStock("SKU-R") == 15);
    service.createDraftOrder("ORD-R1", "C1", 5, {{"SKU-R", 12}});
    assert(inv.availableStock("SKU-R") == 3);

    // Undo Restock (+5) would cause negative availableStock -> MUST reject & keep command on Undo stack!
    expectThrows([&]() { history.undo(); });
    assert(inv.physicalStock("SKU-R") == 15);
    assert(history.undoCount() == 1);
    assert(history.redoCount() == 0);

    // Cancel reservation -> available becomes 15 -> now Undo Restock (+5) succeeds!
    service.cancelOrder("ORD-R1");
    history.undo();
    assert(inv.physicalStock("SKU-R") == 10);
    assert(history.undoCount() == 0);
    assert(history.redoCount() == 1);

    // Redo restores +5, then pushing a new command invalidates Redo stack
    history.redo();
    assert(inv.physicalStock("SKU-R") == 15);
    history.undo();
    assert(history.canRedo());

    history.executeAndPush(std::make_unique<PriceChangeCommand>(inv, "SKU-R", 65000));
    assert(!history.canRedo());
    assert(inv.unitPriceCents("SKU-R") == 65000);
    history.undo();
    assert(inv.unitPriceCents("SKU-R") == 50000);

    // 2. OrderPriorityChangeCommand safe rejection after shipment
    service.createDraftOrder("ORD-P1", "C2", 3, {{"SKU-R", 1}});
    service.confirmPayment("ORD-P1");
    history.executeAndPush(std::make_unique<OrderPriorityChangeCommand>(service, "ORD-P1", 9));
    assert(service.requireOrder("ORD-P1").priorityScore() == 9);
    assert(dispatchIndex.peekTop().priorityScore == 9);

    service.packOrder("ORD-P1");
    service.shipOrder("ORD-P1");
    expectThrows([&]() { history.undo(); });  // Cannot undo priority after Shipped!
    assert(service.requireOrder("ORD-P1").priorityScore() == 9);
}

void testSingleReservationDirectRo0Checks() {
    tests::fakes::FakeClock clock(10);
    tests::fakes::SpyAuditLogger audit;
    {
        StockReservation r("RES-SOLO", "ORD-1", "SKU-1", 3, 10, 910, clock, audit);
        r.commit();
        expectThrows([&]() { r.release(); });
    }
    assert(audit.countAction("RESERVATION_CREATED") == 1);
    assert(audit.countAction("RESERVATION_COMMITTED") == 1);
    assert(audit.countAction("RESERVATION_DESTROYED") == 1);
}

}  // namespace

int main() {
    testPricingSplitAndAtomicDraftReservation();
    testHoldTtlExpiryAndLatePaymentRejection();
    testShipmentDeductionFailedDeliveryReturnAndPriorityDispatch();
    testSr1UndoRedoAndSafeInvariantRejection();
    testSingleReservationDirectRo0Checks();
    std::cout << "[PASS] test_lifecycle_mc2: all OOP MC2 & SR1 lifecycle checks passed.\n";
    return 0;
}
