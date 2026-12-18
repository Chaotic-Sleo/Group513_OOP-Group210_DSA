#ifndef DOMAIN_PORTS_IORDER_EVENT_LISTENER_HPP
#define DOMAIN_PORTS_IORDER_EVENT_LISTENER_HPP

#include <cassert>
#include <stdexcept>
#include <string>

namespace domain::ports {

enum class OrderStatus {
    Draft,
    Confirmed,
    Packed,
    Shipped,
    Delivered,
    Cancelled,
    Expired  // [Hao integration]: Hold TTL expired before payment confirmation (MC2).
};

inline std::string orderStatusToString(OrderStatus status) {
    switch (status) {
        case OrderStatus::Draft:
            return "Draft";
        case OrderStatus::Confirmed:
            return "Confirmed";
        case OrderStatus::Packed:
            return "Packed";
        case OrderStatus::Shipped:
            return "Shipped";
        case OrderStatus::Delivered:
            return "Delivered";
        case OrderStatus::Cancelled:
            return "Cancelled";
        case OrderStatus::Expired:  // [Hao integration]: String mapping for Expired status.
            return "Expired";
    }
    return "Unknown";
}

inline bool isImportantOrderStatus(OrderStatus status) {
    return status == OrderStatus::Confirmed ||
           status == OrderStatus::Shipped ||
           status == OrderStatus::Delivered ||
           status == OrderStatus::Cancelled ||
           status == OrderStatus::Expired;  // [Hao integration]: Notify listeners on hold expiry.
}

// Invariant: !orderId_.empty() && oldStatus_ != newStatus_.
class OrderEvent {
public:
    OrderEvent(const std::string& orderId, OrderStatus oldStatus, OrderStatus newStatus)
        : orderId_(orderId), oldStatus_(oldStatus), newStatus_(newStatus) {
        if (orderId_.empty()) {
            throw std::invalid_argument("Order ID cannot be empty");
        }
        if (oldStatus_ == newStatus_) {
            throw std::invalid_argument("New order status must differ from old status");
        }
        assert(keepsPromise());
    }

    bool keepsPromise() const {
        return !orderId_.empty() && oldStatus_ != newStatus_;
    }

    const std::string& orderId() const { return orderId_; }
    OrderStatus oldStatus() const { return oldStatus_; }
    OrderStatus newStatus() const { return newStatus_; }

private:
    std::string orderId_;
    OrderStatus oldStatus_;
    OrderStatus newStatus_;
};

// Free-function operators: reuse public getters without needing friend.
inline bool operator==(const OrderEvent& lhs, const OrderEvent& rhs) {
    return lhs.orderId() == rhs.orderId() && lhs.oldStatus() == rhs.oldStatus() && lhs.newStatus() == rhs.newStatus();
}

inline bool operator!=(const OrderEvent& lhs, const OrderEvent& rhs) {
    return !(lhs == rhs);
}

// Invariant: Pure abstract listener notified when an order transitions between statuses.
class IOrderEventListener {
public:
    virtual ~IOrderEventListener() = default;
    virtual void onOrderStatusChanged(const OrderEvent& event) = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IORDER_EVENT_LISTENER_HPP
