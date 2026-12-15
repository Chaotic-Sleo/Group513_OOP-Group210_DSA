#ifndef DOMAIN_OBSERVERS_HPP
#define DOMAIN_OBSERVERS_HPP

#include <string>
#include <vector>

#include "domain/ports/IInventoryObserver.hpp"
#include "domain/ports/INotifier.hpp"
#include "domain/ports/IOrderEventListener.hpp"

namespace domain {

// Invariant: notifier_ != nullptr && !department_.empty() && threshold_ >= minThreshold && alertCount_ >= 0.
class LowStockAlertObserver : public ports::IInventoryObserver {
public:
    static constexpr int minThreshold = 1;

    LowStockAlertObserver(ports::INotifier& notifier, const std::string& department, int threshold);

    bool keepsPromise() const;
    void onLowStock(const ports::LowStockEvent& event) override;

    const std::string& department() const { return department_; }
    int threshold() const { return threshold_; }
    int alertCount() const { return alertCount_; }

private:
    ports::INotifier* notifier_;  // Non-owning observer pointer
    std::string department_;
    int threshold_;
    int alertCount_;
};

// Invariant: notifier_ != nullptr && !department_.empty() && notifiedCount_ >= 0.
class OrderLogObserver : public ports::IOrderEventListener {
public:
    OrderLogObserver(ports::INotifier& notifier, const std::string& department, bool onlyImportant = true);

    bool keepsPromise() const;
    void onOrderStatusChanged(const ports::OrderEvent& event) override;

    const std::string& department() const { return department_; }
    bool onlyImportant() const { return onlyImportant_; }
    int notifiedCount() const { return notifiedCount_; }

private:
    ports::INotifier* notifier_;  // Non-owning observer pointer
    std::string department_;
    bool onlyImportant_;
    int notifiedCount_;
};

// Invariant: inventoryObservers_ and orderListeners_ contain no nullptr and no duplicate pointers.
class EventDispatcher {
public:
    bool keepsPromise() const;

    bool addInventoryObserver(ports::IInventoryObserver& observer);
    bool removeInventoryObserver(ports::IInventoryObserver& observer);
    void notifyLowStock(const ports::LowStockEvent& event) const;

    bool addOrderListener(ports::IOrderEventListener& listener);
    bool removeOrderListener(ports::IOrderEventListener& listener);
    void notifyOrderStatusChanged(const ports::OrderEvent& event) const;

    int inventoryObserverCount() const;
    int orderListenerCount() const;

private:
    std::vector<ports::IInventoryObserver*> inventoryObservers_;
    std::vector<ports::IOrderEventListener*> orderListeners_;
};

}  // namespace domain

#endif  // DOMAIN_OBSERVERS_HPP
