#include "domain/UndoCommand.hpp"

#include <cassert>
#include <stdexcept>
#include <utility>

namespace domain {

StockIntakeCommand::StockIntakeCommand(ports::IInventoryPort& inventory,
                                       std::string sku,
                                       std::int64_t quantity)
    : inventory_(inventory),
      sku_(std::move(sku)),
      quantity_(quantity) {
    if (sku_.empty()) {
        throw std::invalid_argument("StockIntakeCommand SKU cannot be empty");
    }
    if (quantity_ <= 0) {
        throw std::invalid_argument("StockIntakeCommand quantity must be positive");
    }
    assert(keepsPromise());
}

bool StockIntakeCommand::keepsPromise() const {
    return !sku_.empty() && quantity_ > 0;
}

std::string StockIntakeCommand::description() const {
    return "Restock(" + sku_ + ", +" + std::to_string(quantity_) + ")";
}

void StockIntakeCommand::execute() {
    inventory_.restock(sku_, quantity_);
}

void StockIntakeCommand::undo() {
    if (inventory_.availableStock(sku_) < quantity_) {
        throw std::logic_error("Cannot undo restock safely: stock is already reserved for SKU " + sku_);
    }
    inventory_.deductAvailableStock(sku_, quantity_);
}

PriceChangeCommand::PriceChangeCommand(ports::IInventoryPort& inventory,
                                       std::string sku,
                                       std::int64_t newPriceCents)
    : inventory_(inventory),
      sku_(std::move(sku)),
      newPriceCents_(newPriceCents),
      oldPriceCents_(0),
      hasExecutedOnce_(false) {
    if (sku_.empty()) {
        throw std::invalid_argument("PriceChangeCommand SKU cannot be empty");
    }
    if (newPriceCents_ < 0) {
        throw std::invalid_argument("PriceChangeCommand price cannot be negative");
    }
    assert(keepsPromise());
}

bool PriceChangeCommand::keepsPromise() const {
    return !sku_.empty() && newPriceCents_ >= 0 && oldPriceCents_ >= 0;
}

std::string PriceChangeCommand::description() const {
    return "ChangePrice(" + sku_ + " -> " + std::to_string(newPriceCents_) + ")";
}

void PriceChangeCommand::execute() {
    if (!hasExecutedOnce_) {
        oldPriceCents_ = inventory_.unitPriceCents(sku_);
        hasExecutedOnce_ = true;
    }
    inventory_.updateUnitPrice(sku_, newPriceCents_);
    assert(keepsPromise());
}

void PriceChangeCommand::undo() {
    if (!hasExecutedOnce_) {
        throw std::logic_error("PriceChangeCommand::undo called before execute");
    }
    inventory_.updateUnitPrice(sku_, oldPriceCents_);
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
