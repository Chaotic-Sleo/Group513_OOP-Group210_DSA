#ifndef DOMAIN_ORDER_HPP
#define DOMAIN_ORDER_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "domain/Money.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "domain/ports/IOrderEventListener.hpp"
#include "domain/ports/IPricingPolicy.hpp"

namespace domain {

// Invariant: quantity_.value() > 0 && unitPrice_ is valid Money.
class OrderLine {
public:
    OrderLine(Sku sku, Quantity quantity, Money unitPrice);

    bool keepsPromise() const;

    const Sku& sku() const { return sku_; }
    const Quantity& quantity() const { return quantity_; }
    const Money& unitPrice() const { return unitPrice_; }
    Money lineSubtotal() const { return unitPrice_.multiply(quantity_.value()); }

private:
    Sku sku_;
    Quantity quantity_;
    Money unitPrice_;
};

// Invariant:
//   !orderId_.empty() && !customerId_.empty() && priorityScore_ >= 0 && createdAtEpoch_ >= 0 &&
//   !lines_.empty() (unique SKUs, single consistent currency) &&
//   rawSubtotalCents_ >= 0 && discountCents_ >= 0 && shippingFeeCents_ >= 0 &&
//   discountCents_ <= rawSubtotalCents_ &&
//   finalTotalCents_ == (rawSubtotalCents_ - discountCents_) + shippingFeeCents_.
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
    const std::string& currency() const { return currency_; }

    std::int64_t rawSubtotalCents() const { return rawSubtotalCents_; }
    std::int64_t discountCents() const { return discountCents_; }
    std::int64_t shippingFeeCents() const { return shippingFeeCents_; }
    std::int64_t finalTotalCents() const { return finalTotalCents_; }
    Money finalTotalMoney() const { return Money(finalTotalCents_, currency_); }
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
    bool hasValidConsistentLines() const;
    std::int64_t computeRawSubtotal() const;

    std::string orderId_;
    std::string customerId_;
    int priorityScore_;
    std::int64_t createdAtEpoch_;
    ports::OrderStatus status_;
    std::vector<OrderLine> lines_;
    std::string currency_;
    std::int64_t rawSubtotalCents_;
    std::int64_t discountCents_;
    std::int64_t shippingFeeCents_;
    std::int64_t finalTotalCents_;
};

}  // namespace domain

#endif  // DOMAIN_ORDER_HPP
