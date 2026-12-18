#include "domain/Order.hpp"

#include <cassert>
#include <limits>
#include <stdexcept>
#include <utility>

namespace domain {

OrderLine::OrderLine(std::string sku, std::int64_t quantity, std::int64_t unitPriceCents)
    : sku_(std::move(sku)),
      quantity_(quantity),
      unitPriceCents_(unitPriceCents) {
    if (sku_.empty()) {
        throw std::invalid_argument("OrderLine SKU cannot be empty");
    }
    if (quantity_ <= 0) {
        throw std::invalid_argument("OrderLine quantity must be positive");
    }
    if (unitPriceCents_ < 0) {
        throw std::invalid_argument("OrderLine unit price cannot be negative");
    }
    if (unitPriceCents_ > 0 &&
        quantity_ > (std::numeric_limits<std::int64_t>::max)() / unitPriceCents_) {
        throw std::overflow_error("OrderLine subtotal overflows int64");
    }
    assert(keepsPromise());
}

bool OrderLine::keepsPromise() const {
    return !sku_.empty() && quantity_ > 0 && unitPriceCents_ >= 0;
}

Order::Order(std::string orderId,
             std::string customerId,
             int priorityScore,
             std::int64_t createdAtEpoch,
             std::vector<OrderLine> lines)
    : orderId_(std::move(orderId)),
      customerId_(std::move(customerId)),
      priorityScore_(priorityScore),
      createdAtEpoch_(createdAtEpoch),
      status_(ports::OrderStatus::Draft),
      lines_(std::move(lines)),
      rawSubtotalCents_(0),
      discountCents_(0),
      shippingFeeCents_(0),
      finalTotalCents_(0) {
    if (orderId_.empty()) {
        throw std::invalid_argument("Order ID cannot be empty");
    }
    if (customerId_.empty()) {
        throw std::invalid_argument("Customer ID cannot be empty");
    }
    if (priorityScore_ < 0) {
        throw std::invalid_argument("Order priorityScore cannot be negative");
    }
    if (createdAtEpoch_ < 0) {
        throw std::invalid_argument("Order createdAtEpoch cannot be negative");
    }
    if (lines_.empty()) {
        throw std::invalid_argument("Order must contain at least one line");
    }
    if (!hasUniqueLineSkus()) {
        throw std::invalid_argument("Order contains duplicate SKU lines");
    }
    rawSubtotalCents_ = computeRawSubtotal();
    finalTotalCents_ = rawSubtotalCents_;
    assert(keepsPromise());
}

bool Order::keepsPromise() const {
    if (orderId_.empty() || customerId_.empty() || priorityScore_ < 0 || createdAtEpoch_ < 0) {
        return false;
    }
    if (lines_.empty() || !hasUniqueLineSkus()) {
        return false;
    }
    if (rawSubtotalCents_ < 0 || discountCents_ < 0 || shippingFeeCents_ < 0) {
        return false;
    }
    if (discountCents_ > rawSubtotalCents_) {
        return false;
    }
    return finalTotalCents_ == (rawSubtotalCents_ - discountCents_) + shippingFeeCents_;
}

bool Order::hasUniqueLineSkus() const {
    for (std::size_t i = 0; i < lines_.size(); ++i) {
        if (!lines_[i].keepsPromise()) {
            return false;
        }
        for (std::size_t j = i + 1; j < lines_.size(); ++j) {
            if (lines_[i].sku() == lines_[j].sku()) {
                return false;
            }
        }
    }
    return true;
}

std::int64_t Order::computeRawSubtotal() const {
    std::int64_t total = 0;
    for (const auto& line : lines_) {
        const std::int64_t lineSub = line.lineSubtotalCents();
        if (total > (std::numeric_limits<std::int64_t>::max)() - lineSub) {
            throw std::overflow_error("Order raw subtotal overflows int64");
        }
        total += lineSub;
    }
    return total;
}

int Order::totalItemCount() const {
    std::int64_t total = 0;
    for (const auto& line : lines_) {
        total += line.quantity();
    }
    if (total > (std::numeric_limits<int>::max)()) {
        return (std::numeric_limits<int>::max)();
    }
    return static_cast<int>(total);
}

bool Order::isTerminal() const {
    return status_ == ports::OrderStatus::Delivered ||
           status_ == ports::OrderStatus::Cancelled ||
           status_ == ports::OrderStatus::Expired;
}

bool Order::canModifyBeforeShipment() const {
    return status_ == ports::OrderStatus::Draft ||
           status_ == ports::OrderStatus::Confirmed ||
           status_ == ports::OrderStatus::Packed;
}

void Order::recalculateTotals(const ports::IPricingPolicy* promoPolicy,
                              const ports::IPricingPolicy* shippingPolicy) {
    if (!canModifyBeforeShipment()) {
        throw std::logic_error("Cannot recalculate totals after shipment or termination");
    }
    if (promoPolicy != nullptr && promoPolicy->category() != ports::PolicyCategory::Promotion) {
        throw std::invalid_argument("promoPolicy must belong to PolicyCategory::Promotion");
    }
    if (shippingPolicy != nullptr && shippingPolicy->category() != ports::PolicyCategory::Shipping) {
        throw std::invalid_argument("shippingPolicy must belong to PolicyCategory::Shipping");
    }

    const int itemCount = totalItemCount();
    std::int64_t discount = 0;
    if (promoPolicy != nullptr) {
        discount = promoPolicy->calculateAmountCents(rawSubtotalCents_, itemCount);
        if (discount < 0) {
            throw std::logic_error("Promotion policy returned negative discount");
        }
        if (discount > rawSubtotalCents_) {
            discount = rawSubtotalCents_;
        }
    }
    const std::int64_t discountedItems = rawSubtotalCents_ - discount;

    std::int64_t shippingFee = 0;
    if (shippingPolicy != nullptr) {
        shippingFee = shippingPolicy->calculateAmountCents(discountedItems, itemCount);
        if (shippingFee < 0) {
            throw std::logic_error("Shipping policy returned negative fee");
        }
    }

    if (discountedItems > (std::numeric_limits<std::int64_t>::max)() - shippingFee) {
        throw std::overflow_error("Order final total overflows int64");
    }

    discountCents_ = discount;
    shippingFeeCents_ = shippingFee;
    finalTotalCents_ = discountedItems + shippingFee;
    assert(keepsPromise());
}

void Order::updatePriorityScore(int newPriorityScore) {
    if (!canModifyBeforeShipment()) {
        throw std::logic_error("Cannot change priority after shipment or termination");
    }
    if (newPriorityScore < 0) {
        throw std::invalid_argument("Order priorityScore cannot be negative");
    }
    priorityScore_ = newPriorityScore;
    assert(keepsPromise());
}

void Order::markConfirmed() {
    if (status_ != ports::OrderStatus::Draft) {
        throw std::logic_error("Order can only transition Draft -> Confirmed");
    }
    status_ = ports::OrderStatus::Confirmed;
    assert(keepsPromise());
}

void Order::markPacked() {
    if (status_ != ports::OrderStatus::Confirmed) {
        throw std::logic_error("Order can only transition Confirmed -> Packed");
    }
    status_ = ports::OrderStatus::Packed;
    assert(keepsPromise());
}

void Order::markShipped() {
    if (status_ != ports::OrderStatus::Packed) {
        throw std::logic_error("Order can only transition Packed -> Shipped");
    }
    status_ = ports::OrderStatus::Shipped;
    assert(keepsPromise());
}

void Order::markDelivered() {
    if (status_ != ports::OrderStatus::Shipped) {
        throw std::logic_error("Order can only transition Shipped -> Delivered");
    }
    status_ = ports::OrderStatus::Delivered;
    assert(keepsPromise());
}

void Order::cancelBeforeShipment() {
    if (!canModifyBeforeShipment()) {
        throw std::logic_error("Cannot cancel order after shipment or termination");
    }
    status_ = ports::OrderStatus::Cancelled;
    assert(keepsPromise());
}

void Order::markExpired() {
    if (status_ != ports::OrderStatus::Draft) {
        throw std::logic_error("Only unpaid Draft orders can expire");
    }
    status_ = ports::OrderStatus::Expired;
    assert(keepsPromise());
}

void Order::markReturnedFromShipping() {
    if (status_ != ports::OrderStatus::Shipped) {
        throw std::logic_error("Only Shipped orders can be returned as failed delivery");
    }
    status_ = ports::OrderStatus::Cancelled;
    assert(keepsPromise());
}

}  // namespace domain
