#include <iostream>
#include <stdexcept>
#include <string>

#include "domain/Observers.hpp"
#include "fakes/FakeNotifier.hpp"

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

using namespace domain;
using namespace domain::ports;
using tests::fakes::FakeNotifier;

// 1. Test Invariant, keepsPromise(), and equality operators
void testEventInvariants() {
    LowStockEvent e1("SKU-01", 3, 5);
    LowStockEvent e2("SKU-01", 3, 5);
    ASSERT_TRUE(e1.keepsPromise());
    ASSERT_EQ(e1, e2);
    ASSERT_TRUE(e1 != LowStockEvent("SKU-01", 0, 5));

    ASSERT_THROWS(LowStockEvent("", 3, 5), std::invalid_argument);
    ASSERT_THROWS(LowStockEvent("SKU-01", -1, 5), std::invalid_argument);
    ASSERT_THROWS(LowStockEvent("SKU-01", 3, 0), std::invalid_argument);

    OrderEvent o1("ORD-01", OrderStatus::Draft, OrderStatus::Confirmed);
    OrderEvent o2("ORD-01", OrderStatus::Draft, OrderStatus::Confirmed);
    ASSERT_TRUE(o1.keepsPromise());
    ASSERT_EQ(o1, o2);
    ASSERT_EQ(orderStatusToString(o1.newStatus()), std::string("Confirmed"));
    ASSERT_EQ(orderStatusToString(OrderStatus::Expired), std::string("Expired"));
    ASSERT_TRUE(isImportantOrderStatus(OrderStatus::Shipped));
    ASSERT_TRUE(isImportantOrderStatus(OrderStatus::Expired));
    ASSERT_TRUE(!isImportantOrderStatus(OrderStatus::Packed));

    OrderEvent expiredEvt("ORD-11", OrderStatus::Draft, OrderStatus::Expired);
    ASSERT_TRUE(expiredEvt.keepsPromise());
    ASSERT_TRUE(expiredEvt != o1);

    ASSERT_THROWS(OrderEvent("", OrderStatus::Draft, OrderStatus::Confirmed), std::invalid_argument);
    ASSERT_THROWS(OrderEvent("ORD-01", OrderStatus::Shipped, OrderStatus::Shipped), std::invalid_argument);
    ASSERT_THROWS(OrderEvent("ORD-11", OrderStatus::Expired, OrderStatus::Expired), std::invalid_argument);
}

// 2. Test LowStockAlertObserver voi FakeNotifier (truong hop bien = nguong, = 0, > nguong)
void testLowStockObserver() {
    FakeNotifier fake;
    LowStockAlertObserver obs(fake, "BoPhanNhapHang", 5);
    ASSERT_TRUE(obs.keepsPromise());

    ASSERT_THROWS(LowStockAlertObserver(fake, "", 5), std::invalid_argument);
    ASSERT_THROWS(LowStockAlertObserver(fake, "BoPhanNhapHang", 0), std::invalid_argument);

    obs.onLowStock(LowStockEvent("SKU-A", 6, 5));  // > nguong -> bo qua
    ASSERT_EQ(fake.count(), 0);
    ASSERT_EQ(obs.alertCount(), 0);

    obs.onLowStock(LowStockEvent("SKU-A", 5, 5));  // == nguong -> bao
    ASSERT_EQ(fake.count(), 1);
    ASSERT_EQ(obs.alertCount(), 1);
    ASSERT_EQ(fake.lastRecipient(), std::string("BoPhanNhapHang"));

    obs.onLowStock(LowStockEvent("SKU-B", 0, 5));  // == 0 -> bao
    ASSERT_EQ(fake.count(), 2);
    ASSERT_EQ(obs.alertCount(), 2);
}

// 3. Test OrderLogObserver (chi bao moc quan trong vs bao tat ca)
void testOrderLogObserver() {
    FakeNotifier fake;
    OrderLogObserver opsObs(fake, "VanHanh", true);
    OrderLogObserver auditObs(fake, "KiemToan", false);
    ASSERT_TRUE(opsObs.keepsPromise());
    ASSERT_TRUE(auditObs.keepsPromise());

    ASSERT_THROWS(OrderLogObserver(fake, "", true), std::invalid_argument);

    OrderEvent packed("ORD-10", OrderStatus::Confirmed, OrderStatus::Packed);
    opsObs.onOrderStatusChanged(packed);    // Packed khong quan trong -> bo qua
    auditObs.onOrderStatusChanged(packed);  // Audit bao het -> nhan
    ASSERT_EQ(opsObs.notifiedCount(), 0);
    ASSERT_EQ(auditObs.notifiedCount(), 1);
    ASSERT_EQ(fake.count(), 1);

    OrderEvent shipped("ORD-10", OrderStatus::Packed, OrderStatus::Shipped);
    opsObs.onOrderStatusChanged(shipped);   // Shipped quan trong -> bao
    ASSERT_EQ(opsObs.notifiedCount(), 1);
    ASSERT_EQ(fake.count(), 2);

    OrderEvent expired("ORD-11", OrderStatus::Draft, OrderStatus::Expired);
    opsObs.onOrderStatusChanged(expired);   // Expired quan trong (het han giu cho) -> bao
    ASSERT_EQ(opsObs.notifiedCount(), 2);
    ASSERT_EQ(fake.count(), 3);
    ASSERT_EQ(fake.lastRecipient(), std::string("VanHanh"));
    ASSERT_EQ(fake.lastMessage(), std::string("[DON HANG] ORD-11: Draft -> Expired"));

    auditObs.onOrderStatusChanged(expired); // Audit bao het -> nhan
    ASSERT_EQ(auditObs.notifiedCount(), 2);
    ASSERT_EQ(fake.count(), 4);
    ASSERT_EQ(fake.lastRecipient(), std::string("KiemToan"));
    ASSERT_EQ(fake.lastMessage(), std::string("[DON HANG] ORD-11: Draft -> Expired"));
}

// 4. Test an toan ngoai le: gui loi thi khong tang bo dem
void testExceptionSafety() {
    FakeNotifier fake;
    LowStockAlertObserver stockObs(fake, "NhapHang", 5);
    OrderLogObserver orderObs(fake, "VanHanh", true);

    fake.setShouldFail(true);
    ASSERT_THROWS(stockObs.onLowStock(LowStockEvent("SKU-9", 2, 5)), std::runtime_error);
    ASSERT_THROWS(orderObs.onOrderStatusChanged(OrderEvent("ORD-9", OrderStatus::Draft, OrderStatus::Cancelled)), std::runtime_error);
    ASSERT_EQ(stockObs.alertCount(), 0);
    ASSERT_EQ(orderObs.notifiedCount(), 0);

    fake.setShouldFail(false);
    stockObs.onLowStock(LowStockEvent("SKU-9", 2, 5));
    ASSERT_EQ(stockObs.alertCount(), 1);
}

// 5. Test EventDispatcher: dang ky, chong trung, da hinh, huy dang ky
void testDispatcherAndPolymorphism() {
    FakeNotifier fake;
    LowStockAlertObserver obs1(fake, "NhapHang", 10);
    LowStockAlertObserver obs2(fake, "QuanLyKho", 3);
    OrderLogObserver ordObs(fake, "VanHanh", true);

    EventDispatcher dispatcher;
    ASSERT_TRUE(dispatcher.keepsPromise());
    dispatcher.notifyLowStock(LowStockEvent("SKU-0", 1, 5));
    ASSERT_EQ(fake.count(), 0);

    ASSERT_TRUE(dispatcher.addInventoryObserver(obs1));
    ASSERT_TRUE(!dispatcher.addInventoryObserver(obs1));
    ASSERT_TRUE(dispatcher.addInventoryObserver(obs2));
    ASSERT_EQ(dispatcher.inventoryObserverCount(), 2);

    ASSERT_TRUE(dispatcher.addOrderListener(ordObs));
    ASSERT_TRUE(!dispatcher.addOrderListener(ordObs));
    ASSERT_EQ(dispatcher.orderListenerCount(), 1);

    dispatcher.notifyLowStock(LowStockEvent("SKU-7", 5, 5));
    ASSERT_EQ(obs1.alertCount(), 1);
    ASSERT_EQ(obs2.alertCount(), 0);

    ASSERT_TRUE(dispatcher.removeInventoryObserver(obs2));
    ASSERT_TRUE(!dispatcher.removeInventoryObserver(obs2));
    ASSERT_EQ(dispatcher.inventoryObserverCount(), 1);

    dispatcher.notifyOrderStatusChanged(OrderEvent("ORD-7", OrderStatus::Draft, OrderStatus::Confirmed));
    ASSERT_EQ(ordObs.notifiedCount(), 1);
}

}  // namespace

int main() {
    testEventInvariants();
    testLowStockObserver();
    testOrderLogObserver();
    testExceptionSafety();
    testDispatcherAndPolymorphism();

    std::cout << "[Long OOP Tests] Passed: " << gPassed << ", Failed: " << gFailed << "\n";
    return gFailed == 0 ? 0 : 1;
}
