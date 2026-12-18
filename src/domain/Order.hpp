#ifndef DOMAIN_ORDER_HPP
#define DOMAIN_ORDER_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "domain/ports/IOrderEventListener.hpp"
#include "domain/ports/IPricingPolicy.hpp"

namespace domain {

// Invariant: !sku_.empty() && quantity_ > 0 && unitPriceCents_ >= 0.
class OrderLine {
public:
    OrderLine(std::string sku, std::int64_t quantity, std::int64_t unitPriceCents);

    bool keepsPromise() const;

    const std::string& sku() const { return sku_; }
    std::int64_t quantity() const { return quantity_; }
    std::int64_t unitPriceCents() const { return unitPriceCents_; }
    std::int64_t lineSubtotalCents() const { return quantity_ * unitPriceCents_; }

private:
    std::string sku_;
    std::int64_t quantity_;
    std::int64_t unitPriceCents_;
};

// Invariant:
//   !orderId_.empty() && !customerId_.empty() && priorityScore_ >= 0 && createdAtEpoch_ >= 0 &&
//   !lines_.empty() (with unique SKUs) &&
//   rawSubtotalCents_ >= 0 && discountCents_ >= 0 && shippingFeeCents_ >= 0 &&
//   finalTotalCents_ == (rawSubtotalCents_ - discountCents_) + shippingFeeCents_ &&
//   discountCents_ <= rawSubtotalCents_.
class Order {
public:
    Order(std::string orderId,
          std::string customerId,
          int priorityScore,
          std::int64_t createdAtEpoch,
          std::vector<OrderLine> lines);

    bool keepsPromise() const;

    const std::string& orderId() const { return orderId_; }
    const std::string& customerId() const { return customerId_; }
    int priorityScore() const { return priorityScore_; }
    std::int64_t createdAtEpoch() const { return createdAtEpoch_; }
    ports::OrderStatus status() const { return status_; }
    const std::vector<OrderLine>& lines() const { return lines_; }

    std::int64_t rawSubtotalCents() const { return rawSubtotalCents_; }
    std::int64_t discountCents() const { return discountCents_; }
    std::int64_t shippingFeeCents() const { return shippingFeeCents_; }
    std::int64_t finalTotalCents() const { return finalTotalCents_; }
    int totalItemCount() const;

    bool isTerminal() const;
    bool canModifyBeforeShipment() const;

    // Applies Promotion to rawSubtotal (floored at 0), then adds non-negative Shipping fee.
    void recalculateTotals(const ports::IPricingPolicy* promoPolicy,
                           const ports::IPricingPolicy* shippingPolicy);

    void updatePriorityScore(int newPriorityScore);

    // Intention-revealing state transitions (no reflexive setStatus setter).
    void markConfirmed();
    void markPacked();
    void markShipped();
    void markDelivered();
    void cancelBeforeShipment();
    void markExpired();
    void markReturnedFromShipping();

private:
    bool hasUniqueLineSkus() const;
    std::int64_t computeRawSubtotal() const;

    std::string orderId_;
    std::string customerId_;
    int priorityScore_;
    std::int64_t createdAtEpoch_;
    ports::OrderStatus status_;
    std::vector<OrderLine> lines_;
    std::int64_t rawSubtotalCents_;
    std::int64_t discountCents_;
    std::int64_t shippingFeeCents_;
    std::int64_t finalTotalCents_;
};

}  // namespace domain

#endif  // DOMAIN_ORDER_HPP
