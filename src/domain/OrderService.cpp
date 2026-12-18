#include "domain/OrderService.hpp"

#include <cassert>
#include <stdexcept>
#include <utility>

namespace domain {

OrderService::OrderService(ports::IInventoryPort& inventory,
                           ports::IOrderDispatchIndex& dispatchIndex,
                           const ports::IClock& clock,
                           ports::IAuditLogger& auditLogger,
                           ports::IOrderEventListener* eventListener,
                           std::int64_t holdTtlSeconds)
    : inventory_(inventory),
      dispatchIndex_(dispatchIndex),
      clock_(clock),
      auditLogger_(auditLogger),
      eventListener_(eventListener),
      holdTtlSeconds_(holdTtlSeconds),
      nextReservationSeq_(1) {
    if (holdTtlSeconds_ <= 0) {
        throw std::invalid_argument("OrderService holdTtlSeconds must be positive");
    }
    assert(keepsPromise());
}

bool OrderService::keepsPromise() const {
    if (holdTtlSeconds_ <= 0) {
        return false;
    }
    for (const auto& order : orders_) {
        if (!order || !order->keepsPromise()) {
            return false;
        }
    }
    for (const auto& res : reservations_) {
        if (!res || !res->keepsPromise()) {
            return false;
        }
    }
    return true;
}

const Order& OrderService::createDraftOrder(const std::string& orderId,
                                            const std::string& customerId,
                                            int priorityScore,
                                            const std::vector<OrderItemRequest>& items,
                                            const ports::IPricingPolicy* promoPolicy,
                                            const ports::IPricingPolicy* shippingPolicy) {
    if (findOrder(orderId) != nullptr) {
        throw std::invalid_argument("Order ID already exists: " + orderId);
    }
    if (items.empty()) {
        throw std::invalid_argument("Order must contain at least one item");
    }

    // Pass 1: Validate all requested items, uniqueness, and stock availability before mutating inventory.
    std::vector<OrderLine> lines;
    lines.reserve(items.size());
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].sku.empty() || items[i].quantity <= 0) {
            throw std::invalid_argument("Invalid SKU or non-positive quantity in order request");
        }
        for (std::size_t j = i + 1; j < items.size(); ++j) {
            if (items[i].sku == items[j].sku) {
                throw std::invalid_argument("Duplicate SKU in order request: " + items[i].sku);
            }
        }
        if (!inventory_.exists(items[i].sku)) {
            throw std::out_of_range("Requested SKU does not exist: " + items[i].sku);
        }
        if (inventory_.availableStock(items[i].sku) < items[i].quantity) {
            throw std::logic_error("Insufficient available stock for SKU: " + items[i].sku);
        }
        const std::int64_t unitPrice = inventory_.unitPriceCents(items[i].sku);
        lines.emplace_back(items[i].sku, items[i].quantity, unitPrice);
    }

    const std::int64_t nowEpoch = clock_.nowEpochSeconds();
    if (nowEpoch < 0) {
        throw std::logic_error("Clock returned negative timestamp");
    }
    const std::int64_t expiresEpoch = nowEpoch + holdTtlSeconds_;

    auto order = std::make_unique<Order>(orderId, customerId, priorityScore, nowEpoch, std::move(lines));
    order->recalculateTotals(promoPolicy, shippingPolicy);

    // Pass 2: Atomically reserve inventory and issue unique StockReservations; rollback on failure.
    std::vector<std::pair<std::string, std::int64_t>> reservedSoFar;
    std::vector<std::unique_ptr<StockReservation>> createdReservations;
    try {
        for (const auto& line : order->lines()) {
            inventory_.reserveStock(line.sku(), line.quantity());
            reservedSoFar.emplace_back(line.sku(), line.quantity());

            const std::string resId = "RES-" + std::to_string(nextReservationSeq_++);
            createdReservations.push_back(std::make_unique<StockReservation>(
                resId,
                orderId,
                line.sku(),
                line.quantity(),
                nowEpoch,
                expiresEpoch,
                clock_,
                auditLogger_));
        }
    } catch (...) {
        for (const auto& pair : reservedSoFar) {
            try {
                inventory_.releaseReservation(pair.first, pair.second);
            } catch (...) {
            }
        }
        throw;
    }

    const Order& orderRef = *order;
    orders_.push_back(std::move(order));
    for (auto& res : createdReservations) {
        reservations_.push_back(std::move(res));
    }

    logOrderAudit("ORDER_CREATED", orderId, "finalTotalCents=" + std::to_string(orderRef.finalTotalCents()));
    assert(keepsPromise());
    return orderRef;
}

void OrderService::confirmPayment(const std::string& orderId) {
    Order& order = requireMutableOrder(orderId);
    if (order.status() != ports::OrderStatus::Draft) {
        throw std::logic_error("confirmPayment requires Draft status");
    }

    const std::int64_t nowEpoch = clock_.nowEpochSeconds();
    bool hasExpiredHold = false;
    for (const auto& res : reservations_) {
        if (res->orderId() == orderId && res->isExpiredAt(nowEpoch)) {
            hasExpiredHold = true;
            break;
        }
    }

    if (hasExpiredHold) {
        expireDraftOrder(order);
        throw std::logic_error("Reservation hold expired before payment confirmation: " + orderId);
    }

    order.markConfirmed();
    dispatchIndex_.enqueue(
        ports::DispatchTicket(order.orderId(), order.priorityScore(), order.createdAtEpoch()));
    logOrderAudit("ORDER_CONFIRMED", orderId, "enqueuedForDispatch=true");
    emitOrderEvent(orderId, ports::OrderStatus::Draft, ports::OrderStatus::Confirmed);
    assert(keepsPromise());
}

std::size_t OrderService::sweepExpiredReservations() {
    const std::int64_t nowEpoch = clock_.nowEpochSeconds();
    std::size_t expiredOrders = 0;

    for (auto& order : orders_) {
        if (order->status() != ports::OrderStatus::Draft) {
            continue;
        }
        bool anyExpired = false;
        for (const auto& res : reservations_) {
            if (res->orderId() == order->orderId() && res->isExpiredAt(nowEpoch)) {
                anyExpired = true;
                break;
            }
        }
        if (anyExpired) {
            expireDraftOrder(*order);
            ++expiredOrders;
        }
    }

    assert(keepsPromise());
    return expiredOrders;
}

void OrderService::packOrder(const std::string& orderId) {
    Order& order = requireMutableOrder(orderId);
    order.markPacked();
    logOrderAudit("ORDER_PACKED", orderId, "");
    emitOrderEvent(orderId, ports::OrderStatus::Confirmed, ports::OrderStatus::Packed);
    assert(keepsPromise());
}

void OrderService::shipOrder(const std::string& orderId) {
    Order& order = requireMutableOrder(orderId);
    order.markShipped();

    for (auto& res : reservations_) {
        if (res->orderId() == orderId && res->isActive()) {
            inventory_.commitReservation(res->sku(), res->quantity());
            res->commit();
        }
    }
    if (dispatchIndex_.contains(orderId)) {
        dispatchIndex_.remove(orderId);
    }

    logOrderAudit("ORDER_SHIPPED", orderId, "reservationsCommitted=true");
    emitOrderEvent(orderId, ports::OrderStatus::Packed, ports::OrderStatus::Shipped);
    assert(keepsPromise());
}

void OrderService::deliverOrder(const std::string& orderId) {
    Order& order = requireMutableOrder(orderId);
    order.markDelivered();
    logOrderAudit("ORDER_DELIVERED", orderId, "");
    emitOrderEvent(orderId, ports::OrderStatus::Shipped, ports::OrderStatus::Delivered);
    assert(keepsPromise());
}

void OrderService::returnFailedDelivery(const std::string& orderId) {
    Order& order = requireMutableOrder(orderId);
    order.markReturnedFromShipping();

    for (const auto& line : order.lines()) {
        inventory_.restock(line.sku(), line.quantity());
    }

    logOrderAudit("ORDER_RETURNED_FAILED_DELIVERY", orderId, "physicalStockRestored=true");
    emitOrderEvent(orderId, ports::OrderStatus::Shipped, ports::OrderStatus::Cancelled);
    assert(keepsPromise());
}

void OrderService::cancelOrder(const std::string& orderId) {
    Order& order = requireMutableOrder(orderId);
    const ports::OrderStatus oldStatus = order.status();
    order.cancelBeforeShipment();

    releaseActiveReservationsFor(orderId);
    if (dispatchIndex_.contains(orderId)) {
        dispatchIndex_.remove(orderId);
    }

    logOrderAudit("ORDER_CANCELLED", orderId, "previous=" + ports::orderStatusToString(oldStatus));
    emitOrderEvent(orderId, oldStatus, ports::OrderStatus::Cancelled);
    assert(keepsPromise());
}

void OrderService::updateOrderPriority(const std::string& orderId, int newPriorityScore) {
    Order& order = requireMutableOrder(orderId);
    order.updatePriorityScore(newPriorityScore);
    if (dispatchIndex_.contains(orderId)) {
        dispatchIndex_.updatePriority(orderId, newPriorityScore);
    }
    logOrderAudit("ORDER_PRIORITY_UPDATED", orderId, "newPriority=" + std::to_string(newPriorityScore));
    assert(keepsPromise());
}

std::string OrderService::dispatchNextOrder() {
    if (dispatchIndex_.empty()) {
        throw std::out_of_range("OrderService::dispatchNextOrder: dispatch queue is empty");
    }
    const ports::DispatchTicket ticket = dispatchIndex_.popTop();
    logOrderAudit("ORDER_DISPATCHED",
                  ticket.orderId,
                  "priority=" + std::to_string(ticket.priorityScore));
    assert(keepsPromise());
    return ticket.orderId;
}

const Order* OrderService::findOrder(const std::string& orderId) const {
    for (const auto& order : orders_) {
        if (order->orderId() == orderId) {
            return order.get();
        }
    }
    return nullptr;
}

const Order& OrderService::requireOrder(const std::string& orderId) const {
    const Order* found = findOrder(orderId);
    if (found == nullptr) {
        throw std::out_of_range("Order not found: " + orderId);
    }
    return *found;
}

std::vector<const StockReservation*> OrderService::reservationsForOrder(const std::string& orderId) const {
    std::vector<const StockReservation*> result;
    for (const auto& res : reservations_) {
        if (res->orderId() == orderId) {
            result.push_back(res.get());
        }
    }
    return result;
}

Order* OrderService::findMutableOrder(const std::string& orderId) {
    for (auto& order : orders_) {
        if (order->orderId() == orderId) {
            return order.get();
        }
    }
    return nullptr;
}

Order& OrderService::requireMutableOrder(const std::string& orderId) {
    Order* found = findMutableOrder(orderId);
    if (found == nullptr) {
        throw std::out_of_range("Order not found: " + orderId);
    }
    return *found;
}

void OrderService::releaseActiveReservationsFor(const std::string& orderId) {
    for (auto& res : reservations_) {
        if (res->orderId() == orderId && res->isActive()) {
            inventory_.releaseReservation(res->sku(), res->quantity());
            res->release();
        }
    }
}

void OrderService::expireDraftOrder(Order& order) {
    const std::string& orderId = order.orderId();
    for (auto& res : reservations_) {
        if (res->orderId() == orderId && res->isActive()) {
            inventory_.releaseReservation(res->sku(), res->quantity());
            res->expire();
        }
    }
    order.markExpired();
    logOrderAudit("ORDER_EXPIRED", orderId, "holdTtlExceeded=true");
    emitOrderEvent(orderId, ports::OrderStatus::Draft, ports::OrderStatus::Expired);
}

void OrderService::emitOrderEvent(const std::string& orderId,
                                  ports::OrderStatus oldStatus,
                                  ports::OrderStatus newStatus) {
    if (eventListener_ != nullptr) {
        eventListener_->onOrderStatusChanged(ports::OrderEvent(orderId, oldStatus, newStatus));
    }
}

void OrderService::logOrderAudit(const std::string& action,
                                 const std::string& orderId,
                                 const std::string& detail) {
    const std::int64_t now = clock_.nowEpochSeconds();
    auditLogger_.record(
        ports::AuditEntry(now < 0 ? 0 : now, "OrderService", action, orderId, detail));
}

}  // namespace domain
