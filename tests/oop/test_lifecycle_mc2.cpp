#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "domain/Inventory.hpp"
#include "domain/Money.hpp"
#include "domain/Observers.hpp"
#include "domain/Order.hpp"
#include "domain/OrderService.hpp"
#include "domain/PolicyFactory.hpp"
#include "domain/Product.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "domain/StockReservation.hpp"
#include "domain/UndoCommand.hpp"
#include "dsa/adapters/DualStackCommandHistory.hpp"
#include "dsa/adapters/OrderDispatchHeapAdapter.hpp"
#include "dsa/adapters/ProductHashIndex.hpp"
#include "fakes/FakeClock.hpp"
#include "fakes/FakeNotifier.hpp"
#include "fakes/SpyLogger.hpp"

using domain::FixedAmountDiscountPolicy;
using domain::FlatShippingPolicy;
using domain::Inventory;
using domain::Money;
using domain::Order;
using domain::OrderLogObserver;
using domain::OrderPriorityChangeCommand;
using domain::OrderService;
using domain::PolicyFactory;
using domain::PriceChangeCommand;
using domain::Product;
using domain::Quantity;
using domain::ReservationState;
using domain::Sku;
using domain::StockIntakeCommand;
using domain::StockReservation;
using domain::ports::OrderStatus;

namespace {

int gPassed = 0;

void requireTrue(bool condition, const char* expr, int line) {
    if (!condition) {
        std::cerr << "[FAIL] Line " << line << ": " << expr << "\n";
        std::exit(1);
    }
    ++gPassed;
}

#define CHECK(expr) requireTrue((expr), #expr, __LINE__)

template <typename Fn>
void expectThrows(Fn&& fn) {
    bool threw = false;
    try {
        fn();
    } catch (const std::exception&) {
        threw = true;
    }
    CHECK(threw);
}

std::size_t countAuditAction(const tests::fakes::SpyLogger& logger, const std::string& action) {
    std::size_t count = 0;
    for (const auto& entry : logger.entries()) {
        if (entry.action() == action) {
            ++count;
        }
    }
    return count;
}

void testPricingSplitAndAtomicDraftReservation() {
    Inventory inv(std::make_unique<dsa::adapters::ProductHashIndex>(32));
    inv.addProduct(Product(Sku("SKU-A"), "Mechanical Keyboard", Money(100000, "VND"), Quantity(10)));
    inv.addProduct(Product(Sku("SKU-B"), "Gaming Mouse", Money(50000, "VND"), Quantity(2)));

    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    tests::fakes::FakeClock clock(1700000000);
    tests::fakes::SpyLogger logger;
    tests::fakes::FakeNotifier notifier;
    OrderLogObserver orderObserver(notifier, "OPS-TEAM", true);
    OrderService service(inv, dispatchIndex, clock, logger, &orderObserver, 900);

    // Atomic rollback: SKU-A available (10), SKU-B only 2 -> requesting 5 fails without holding SKU-A.
    expectThrows([&]() {
        service.createDraftOrder("ORD-FAIL",
                                 "CUST-1",
                                 5,
                                 {{"SKU-A", 3}, {"SKU-B", 5}});
    });
    CHECK(inv.requireProduct(Sku("SKU-A")).availableStock() == Quantity(10));
    CHECK(inv.requireProduct(Sku("SKU-A")).reservedStock() == Quantity(0));
    CHECK(service.orderCount() == 0);
    CHECK(service.reservationCount() == 0);

    // Create policies using Dat's PolicyFactory (promo exceeds subtotal -> floored at 0; shipping added separately).
    PolicyFactory policyFactory;
    auto bigPromo = policyFactory.createFromLine("PROMO-500K,fixed_discount,amount,500000,0");
    auto shipFee = policyFactory.createFromLine("SHIP-STD,flat_shipping,fee,30000,");

    const Order& ord = service.createDraftOrder("ORD-1",
                                                "CUST-1",
                                                5,
                                                {{"sku-a", 2}},
                                                bigPromo.get(),
                                                shipFee.get());
    CHECK(ord.rawSubtotalCents() == 200000);
    CHECK(ord.discountCents() == 200000);
    CHECK(ord.shippingFeeCents() == 30000);
    CHECK(ord.finalTotalCents() == 30000);
    CHECK(ord.currency() == "VND");
    CHECK(inv.requireProduct(Sku("SKU-A")).physicalStock() == Quantity(10));
    CHECK(inv.requireProduct(Sku("SKU-A")).reservedStock() == Quantity(2));
    CHECK(inv.requireProduct(Sku("SKU-A")).availableStock() == Quantity(8));
    CHECK(countAuditAction(logger, "RESERVATION_CREATED") == 1);
}

void testHoldTtlExpiryAndLatePaymentRejection() {
    Inventory inv(std::make_unique<dsa::adapters::ProductHashIndex>(16));
    inv.addProduct(Product(Sku("SKU-X"), "USB-C Cable", Money(25000, "VND"), Quantity(5)));

    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    tests::fakes::FakeClock clock(1000);
    tests::fakes::SpyLogger logger;
    tests::fakes::FakeNotifier notifier;
    OrderLogObserver orderObserver(notifier, "OPS-TEAM", true);
    OrderService service(inv, dispatchIndex, clock, logger, &orderObserver, 900);

    service.createDraftOrder("ORD-EXP", "CUST-2", 4, {{"SKU-X", 3}});
    CHECK(inv.requireProduct(Sku("SKU-X")).availableStock() == Quantity(2));

    // Advance clock past 15-minute (900s) hold TTL.
    clock.advanceSeconds(901);

    expectThrows([&]() { service.confirmPayment("ORD-EXP"); });
    CHECK(service.requireOrder("ORD-EXP").status() == OrderStatus::Expired);
    CHECK(inv.requireProduct(Sku("SKU-X")).physicalStock() == Quantity(5));
    CHECK(inv.requireProduct(Sku("SKU-X")).reservedStock() == Quantity(0));
    CHECK(inv.requireProduct(Sku("SKU-X")).availableStock() == Quantity(5));
    CHECK(countAuditAction(logger, "RESERVATION_EXPIRED") == 1);
    CHECK(orderObserver.notifiedCount() == 1);

    // Batch sweep expired reservations
    service.createDraftOrder("ORD-SWEEP", "CUST-3", 2, {{"SKU-X", 2}});
    clock.advanceMinutes(16);
    const std::size_t expiredCount = service.sweepExpiredReservations();
    CHECK(expiredCount == 1);
    CHECK(service.requireOrder("ORD-SWEEP").status() == OrderStatus::Expired);
    CHECK(inv.requireProduct(Sku("SKU-X")).availableStock() == Quantity(5));
    CHECK(orderObserver.notifiedCount() == 2);

    auto resList = service.reservationsForOrder("ORD-EXP");
    CHECK(resList.size() == 1);
    CHECK(resList[0]->state() == ReservationState::Expired);
}

void testShipmentDeductionFailedDeliveryReturnAndPriorityDispatch() {
    Inventory inv(std::make_unique<dsa::adapters::ProductHashIndex>(16));
    inv.addProduct(Product(Sku("SKU-1"), "SSD NVMe", Money(1000000, "VND"), Quantity(10)));

    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    tests::fakes::FakeClock clock(2000);
    tests::fakes::SpyLogger logger;
    tests::fakes::FakeNotifier notifier;
    OrderLogObserver orderObserver(notifier, "WAREHOUSE", true);

    {
        OrderService service(inv, dispatchIndex, clock, logger, &orderObserver, 900);
        service.createDraftOrder("ORD-LOW", "C1", 2, {{"SKU-1", 2}});
        clock.advanceSeconds(1);
        service.createDraftOrder("ORD-HIGH", "C2", 8, {{"SKU-1", 3}});
        clock.advanceSeconds(1);
        service.createDraftOrder("ORD-TIE", "C3", 8, {{"SKU-1", 1}});

        service.confirmPayment("ORD-LOW");
        service.confirmPayment("ORD-HIGH");
        service.confirmPayment("ORD-TIE");

        // Dynamic O(log N) priority update inside IndexedHeap
        service.updateOrderPriority("ORD-LOW", 15);
        CHECK(service.dispatchNextOrder() == "ORD-LOW");
        CHECK(service.dispatchNextOrder() == "ORD-HIGH");  // Same priority 8, earlier createdAtEpoch
        CHECK(service.dispatchNextOrder() == "ORD-TIE");

        // Ship ORD-HIGH: physical stock deducted only upon Shipped
        service.packOrder("ORD-HIGH");
        CHECK(inv.requireProduct(Sku("SKU-1")).physicalStock() == Quantity(10));
        service.shipOrder("ORD-HIGH");
        CHECK(inv.requireProduct(Sku("SKU-1")).physicalStock() == Quantity(7));
        CHECK(inv.requireProduct(Sku("SKU-1")).reservedStock() == Quantity(3));
        CHECK(countAuditAction(logger, "RESERVATION_COMMITTED") == 1);

        // Return failed delivery -> physical stock restored
        service.returnFailedDelivery("ORD-HIGH");
        CHECK(service.requireOrder("ORD-HIGH").status() == OrderStatus::Cancelled);
        CHECK(inv.requireProduct(Sku("SKU-1")).physicalStock() == Quantity(10));
        CHECK(inv.requireProduct(Sku("SKU-1")).availableStock() == Quantity(7));

        // Cancel ORD-LOW once -> no double release allowed
        service.cancelOrder("ORD-LOW");
        CHECK(inv.requireProduct(Sku("SKU-1")).reservedStock() == Quantity(1));
        expectThrows([&]() { service.cancelOrder("ORD-LOW"); });
        CHECK(inv.requireProduct(Sku("SKU-1")).reservedStock() == Quantity(1));
    }

    CHECK(countAuditAction(logger, "RESERVATION_DESTROYED") == 3);
}

void testSr1UndoRedoAndSafeInvariantRejection() {
    Inventory inv(std::make_unique<dsa::adapters::ProductHashIndex>(16));
    inv.addProduct(Product(Sku("SKU-R"), "Monitor 27\"", Money(5000000, "VND"), Quantity(10)));

    dsa::adapters::OrderDispatchHeapAdapter dispatchIndex;
    tests::fakes::FakeClock clock(5000);
    tests::fakes::SpyLogger logger;
    OrderService service(inv, dispatchIndex, clock, logger, nullptr, 900);
    dsa::adapters::DualStackCommandHistory history;

    // 1. Restock +5 -> physical=15; customer reserves 12 -> available=3
    history.executeAndPush(std::make_unique<StockIntakeCommand>(inv, Sku("SKU-R"), Quantity(5)));
    CHECK(inv.requireProduct(Sku("SKU-R")).physicalStock() == Quantity(15));
    service.createDraftOrder("ORD-R1", "C1", 5, {{"SKU-R", 12}});
    CHECK(inv.requireProduct(Sku("SKU-R")).availableStock() == Quantity(3));

    // Reject Undo Restock (+5) cleanly without popping command from Undo stack
    expectThrows([&]() { history.undo(); });
    CHECK(inv.requireProduct(Sku("SKU-R")).physicalStock() == Quantity(15));
    CHECK(history.undoCount() == 1);
    CHECK(history.redoCount() == 0);

    // Cancel reservation -> available becomes 15 -> now Undo succeeds via Inventory::deductAvailableStock
    service.cancelOrder("ORD-R1");
    history.undo();
    CHECK(inv.requireProduct(Sku("SKU-R")).physicalStock() == Quantity(10));
    CHECK(history.undoCount() == 0);
    CHECK(history.redoCount() == 1);

    // Redo then new command invalidates Redo stack
    history.redo();
    CHECK(inv.requireProduct(Sku("SKU-R")).physicalStock() == Quantity(15));
    history.undo();
    CHECK(history.canRedo());

    history.executeAndPush(
        std::make_unique<PriceChangeCommand>(inv, Sku("SKU-R"), Money(6500000, "VND")));
    CHECK(!history.canRedo());
    CHECK(inv.requireProduct(Sku("SKU-R")).unitPrice() == Money(6500000, "VND"));
    history.undo();
    CHECK(inv.requireProduct(Sku("SKU-R")).unitPrice() == Money(5000000, "VND"));

    // 2. OrderPriorityChangeCommand safe rejection after shipment
    service.createDraftOrder("ORD-P1", "C2", 3, {{"SKU-R", 1}});
    service.confirmPayment("ORD-P1");
    history.executeAndPush(std::make_unique<OrderPriorityChangeCommand>(service, "ORD-P1", 9));
    CHECK(service.requireOrder("ORD-P1").priorityScore() == 9);
    CHECK(dispatchIndex.peekTop().priorityScore == 9);

    service.packOrder("ORD-P1");
    service.shipOrder("ORD-P1");
    expectThrows([&]() { history.undo(); });
    CHECK(service.requireOrder("ORD-P1").priorityScore() == 9);
}

void testSingleReservationDirectChecks() {
    tests::fakes::FakeClock clock(10);
    tests::fakes::SpyLogger logger;
    {
        StockReservation r("RES-SOLO", "ORD-1", Sku("SKU-1"), Quantity(3), 10, 910, clock, logger);
        r.commit();
        expectThrows([&]() { r.release(); });
    }
    CHECK(countAuditAction(logger, "RESERVATION_CREATED") == 1);
    CHECK(countAuditAction(logger, "RESERVATION_COMMITTED") == 1);
    CHECK(countAuditAction(logger, "RESERVATION_DESTROYED") == 1);
}

}  // namespace

int main() {
    testPricingSplitAndAtomicDraftReservation();
    testHoldTtlExpiryAndLatePaymentRejection();
    testShipmentDeductionFailedDeliveryReturnAndPriorityDispatch();
    testSr1UndoRedoAndSafeInvariantRejection();
    testSingleReservationDirectChecks();
    std::cout << "[PASS] test_lifecycle_mc2: Passed: " << gPassed << ", Failed: 0\n";
    return 0;
}
