#ifndef DOMAIN_ORDER_SERVICE_HPP
#define DOMAIN_ORDER_SERVICE_HPP

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "domain/Order.hpp"
#include "domain/StockReservation.hpp"
#include "domain/ports/IAuditLogger.hpp"
#include "domain/ports/IClock.hpp"
#include "domain/ports/IInventoryPort.hpp"
#include "domain/ports/IOrderDispatchIndex.hpp"
#include "domain/ports/IOrderEventListener.hpp"
#include "domain/ports/IPricingPolicy.hpp"

namespace domain {

struct OrderItemRequest {
    std::string sku;
    std::int64_t quantity = 0;
};

// Domain Service orchestrating order lifecycle, atomic MC2 reservations, 15-min TTL expiry,
// dispatch priority synchronization (MC2a), and domain event / audit emission.
// Rule of Zero: owns Orders and StockReservations exclusively via std::unique_ptr.
// Dependency Injection: borrows all external ports via Constructor Injection.
class OrderService {
public:
    static constexpr std::int64_t kDefaultHoldTtlSeconds = 900;

    OrderService(ports::IInventoryPort& inventory,
                 ports::IOrderDispatchIndex& dispatchIndex,
                 const ports::IClock& clock,
                 ports::IAuditLogger& auditLogger,
                 ports::IOrderEventListener* eventListener = nullptr,
                 std::int64_t holdTtlSeconds = kDefaultHoldTtlSeconds);

    bool keepsPromise() const;

    const Order& createDraftOrder(const std::string& orderId,
                                  const std::string& customerId,
                                  int priorityScore,
                                  const std::vector<OrderItemRequest>& items,
                                  const ports::IPricingPolicy* promoPolicy = nullptr,
                                  const ports::IPricingPolicy* shippingPolicy = nullptr);

    void confirmPayment(const std::string& orderId);
    std::size_t sweepExpiredReservations();
    void packOrder(const std::string& orderId);
    void shipOrder(const std::string& orderId);
    void deliverOrder(const std::string& orderId);
    void returnFailedDelivery(const std::string& orderId);
    void cancelOrder(const std::string& orderId);
    void updateOrderPriority(const std::string& orderId, int newPriorityScore);
    std::string dispatchNextOrder();

    const Order* findOrder(const std::string& orderId) const;
    const Order& requireOrder(const std::string& orderId) const;
    std::vector<const StockReservation*> reservationsForOrder(const std::string& orderId) const;
    std::size_t orderCount() const { return orders_.size(); }
    std::size_t reservationCount() const { return reservations_.size(); }
    std::int64_t holdTtlSeconds() const { return holdTtlSeconds_; }

private:
    Order* findMutableOrder(const std::string& orderId);
    Order& requireMutableOrder(const std::string& orderId);
    void releaseActiveReservationsFor(const std::string& orderId);
    void expireDraftOrder(Order& order);
    void emitOrderEvent(const std::string& orderId,
                        ports::OrderStatus oldStatus,
                        ports::OrderStatus newStatus);
    void logOrderAudit(const std::string& action,
                       const std::string& orderId,
                       const std::string& detail);

    ports::IInventoryPort& inventory_;
    ports::IOrderDispatchIndex& dispatchIndex_;
    const ports::IClock& clock_;
    ports::IAuditLogger& auditLogger_;
    ports::IOrderEventListener* eventListener_;  // Optional non-owning observer
    std::int64_t holdTtlSeconds_;
    std::int64_t nextReservationSeq_;

    std::vector<std::unique_ptr<Order>> orders_;
    std::vector<std::unique_ptr<StockReservation>> reservations_;
};

}  // namespace domain

#endif  // DOMAIN_ORDER_SERVICE_HPP
