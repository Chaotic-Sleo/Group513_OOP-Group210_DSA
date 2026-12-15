#include "domain/Observers.hpp"

#include <cassert>
#include <cstddef>
#include <stdexcept>

namespace domain {

LowStockAlertObserver::LowStockAlertObserver(ports::INotifier& notifier, const std::string& department, int threshold)
    : notifier_(&notifier),
      department_(department),
      threshold_(threshold),
      alertCount_(0) {
    if (department_.empty()) {
        throw std::invalid_argument("Department name cannot be empty");
    }
    if (threshold_ < minThreshold) {
        throw std::invalid_argument("Alert threshold must be >= 1");
    }
    assert(keepsPromise());
}

bool LowStockAlertObserver::keepsPromise() const {
    return notifier_ != nullptr && !department_.empty() && threshold_ >= minThreshold && alertCount_ >= 0;
}

void LowStockAlertObserver::onLowStock(const ports::LowStockEvent& event) {
    if (event.availableQty() > threshold_) {
        return;
    }

    const std::string msg = "[CANH BAO TON KHO] SKU=" + event.sku() + " | Con lai=" + std::to_string(event.availableQty()) + " | Nguong=" + std::to_string(threshold_);

    notifier_->send(department_, msg);
    ++alertCount_;
    assert(keepsPromise());
}

OrderLogObserver::OrderLogObserver(ports::INotifier& notifier, const std::string& department, bool onlyImportant)
    : notifier_(&notifier),
      department_(department),
      onlyImportant_(onlyImportant),
      notifiedCount_(0) {
    if (department_.empty()) {
        throw std::invalid_argument("Department name cannot be empty");
    }
    assert(keepsPromise());
}

bool OrderLogObserver::keepsPromise() const {
    return notifier_ != nullptr && !department_.empty() && notifiedCount_ >= 0;
}

void OrderLogObserver::onOrderStatusChanged(const ports::OrderEvent& event) {
    if (onlyImportant_ && !ports::isImportantOrderStatus(event.newStatus())) {
        return;
    }

    const std::string msg = "[DON HANG] " + event.orderId() + ": " + ports::orderStatusToString(event.oldStatus()) + " -> " + ports::orderStatusToString(event.newStatus());

    notifier_->send(department_, msg);
    ++notifiedCount_;
    assert(keepsPromise());
}

bool EventDispatcher::keepsPromise() const {
    for (std::size_t i = 0; i < inventoryObservers_.size(); ++i) {
        if (inventoryObservers_[i] == nullptr) {
            return false;
        }
        for (std::size_t j = i + 1; j < inventoryObservers_.size(); ++j) {
            if (inventoryObservers_[i] == inventoryObservers_[j]) {
                return false;
            }
        }
    }
    for (std::size_t i = 0; i < orderListeners_.size(); ++i) {
        if (orderListeners_[i] == nullptr) {
            return false;
        }
        for (std::size_t j = i + 1; j < orderListeners_.size(); ++j) {
            if (orderListeners_[i] == orderListeners_[j]) {
                return false;
            }
        }
    }
    return true;
}

bool EventDispatcher::addInventoryObserver(ports::IInventoryObserver& observer) {
    for (std::size_t i = 0; i < inventoryObservers_.size(); ++i) {
        if (inventoryObservers_[i] == &observer) {
            return false;
        }
    }
    inventoryObservers_.push_back(&observer);
    assert(keepsPromise());
    return true;
}

bool EventDispatcher::removeInventoryObserver(ports::IInventoryObserver& observer) {
    for (auto it = inventoryObservers_.begin(); it != inventoryObservers_.end(); ++it) {
        if (*it == &observer) {
            inventoryObservers_.erase(it);
            assert(keepsPromise());
            return true;
        }
    }
    return false;
}

void EventDispatcher::notifyLowStock(const ports::LowStockEvent& event) const {
    for (std::size_t i = 0; i < inventoryObservers_.size(); ++i) {
        inventoryObservers_[i]->onLowStock(event);
    }
}

bool EventDispatcher::addOrderListener(ports::IOrderEventListener& listener) {
    for (std::size_t i = 0; i < orderListeners_.size(); ++i) {
        if (orderListeners_[i] == &listener) {
            return false;
        }
    }
    orderListeners_.push_back(&listener);
    assert(keepsPromise());
    return true;
}

bool EventDispatcher::removeOrderListener(ports::IOrderEventListener& listener) {
    for (auto it = orderListeners_.begin(); it != orderListeners_.end(); ++it) {
        if (*it == &listener) {
            orderListeners_.erase(it);
            assert(keepsPromise());
            return true;
        }
    }
    return false;
}

void EventDispatcher::notifyOrderStatusChanged(const ports::OrderEvent& event) const {
    for (std::size_t i = 0; i < orderListeners_.size(); ++i) {
        orderListeners_[i]->onOrderStatusChanged(event);
    }
}

int EventDispatcher::inventoryObserverCount() const {
    return static_cast<int>(inventoryObservers_.size());
}

int EventDispatcher::orderListenerCount() const {
    return static_cast<int>(orderListeners_.size());
}

}  // namespace domain
