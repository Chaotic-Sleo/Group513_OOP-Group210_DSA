#include "domain/UndoCommand.hpp"

#include <cassert>
#include <stdexcept>
#include <utility>

namespace domain {

StockIntakeCommand::StockIntakeCommand(Inventory& inventory, Sku sku, Quantity quantity)
    : inventory_(inventory),
      sku_(std::move(sku)),
      quantity_(quantity) {
    if (quantity_.isZero()) {
        throw std::invalid_argument("StockIntakeCommand quantity must be positive");
    }
    assert(keepsPromise());
}

bool StockIntakeCommand::keepsPromise() const {
    return !sku_.value().empty() && !quantity_.isZero();
}

std::string StockIntakeCommand::description() const {
    return "Restock(" + sku_.value() + ", +" + std::to_string(quantity_.value()) + ")";
}

void StockIntakeCommand::execute() {
    inventory_.restock(sku_, quantity_);
}

void StockIntakeCommand::undo() {
    const Product& product = inventory_.requireProduct(sku_);
    if (product.availableStock() < quantity_) {
        throw std::logic_error(
            "Cannot undo restock safely: stock is already reserved for SKU " + sku_.value());
    }
    inventory_.deductAvailableStock(sku_, quantity_);
}

PriceChangeCommand::PriceChangeCommand(Inventory& inventory, Sku sku, Money newPrice)
    : inventory_(inventory),
      sku_(std::move(sku)),
      newPrice_(std::move(newPrice)),
      oldPrice_(std::nullopt) {
    assert(keepsPromise());
}

bool PriceChangeCommand::keepsPromise() const {
    return !sku_.value().empty() && newPrice_.amount() >= 0;
}

std::string PriceChangeCommand::description() const {
    return "ChangePrice(" + sku_.value() + " -> " + newPrice_.format() + ")";
}

void PriceChangeCommand::execute() {
    if (!oldPrice_.has_value()) {
        oldPrice_ = inventory_.requireProduct(sku_).unitPrice();
    }
    inventory_.updatePrice(sku_, newPrice_);
    assert(keepsPromise());
}

void PriceChangeCommand::undo() {
    if (!oldPrice_.has_value()) {
        throw std::logic_error("PriceChangeCommand::undo called before execute");
    }
    inventory_.updatePrice(sku_, *oldPrice_);
    assert(keepsPromise());
}

OrderPriorityChangeCommand::OrderPriorityChangeCommand(OrderService& orderService,
                                                       std::string orderId,
                                                       int newPriorityScore)
    : orderService_(orderService),
      orderId_(std::move(orderId)),
      newPriorityScore_(newPriorityScore),
      oldPriorityScore_(0),
      hasExecutedOnce_(false) {
    if (orderId_.empty()) {
        throw std::invalid_argument("OrderPriorityChangeCommand orderId cannot be empty");
    }
    if (newPriorityScore_ < 0) {
        throw std::invalid_argument("OrderPriorityChangeCommand priority cannot be negative");
    }
    assert(keepsPromise());
}

bool OrderPriorityChangeCommand::keepsPromise() const {
    return !orderId_.empty() && newPriorityScore_ >= 0 && oldPriorityScore_ >= 0;
}

std::string OrderPriorityChangeCommand::description() const {
    return "ChangePriority(" + orderId_ + " -> " + std::to_string(newPriorityScore_) + ")";
}

void OrderPriorityChangeCommand::execute() {
    const Order& order = orderService_.requireOrder(orderId_);
    if (!order.canModifyBeforeShipment()) {
        throw std::logic_error("Cannot change priority on shipped/terminal order: " + orderId_);
    }
    if (!hasExecutedOnce_) {
        oldPriorityScore_ = order.priorityScore();
        hasExecutedOnce_ = true;
    }
    orderService_.updateOrderPriority(orderId_, newPriorityScore_);
    assert(keepsPromise());
}

void OrderPriorityChangeCommand::undo() {
    if (!hasExecutedOnce_) {
        throw std::logic_error("OrderPriorityChangeCommand::undo called before execute");
    }
    const Order& order = orderService_.requireOrder(orderId_);
    if (!order.canModifyBeforeShipment()) {
        throw std::logic_error(
            "Cannot undo priority change: order is already shipped/terminal: " + orderId_);
    }
    orderService_.updateOrderPriority(orderId_, oldPriorityScore_);
    assert(keepsPromise());
}

}  // namespace domain
