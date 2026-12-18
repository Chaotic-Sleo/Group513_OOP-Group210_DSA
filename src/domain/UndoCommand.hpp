#ifndef DOMAIN_UNDO_COMMAND_HPP
#define DOMAIN_UNDO_COMMAND_HPP

#include <optional>
#include <string>

#include "domain/Inventory.hpp"
#include "domain/Money.hpp"
#include "domain/OrderService.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "domain/ports/ICommandHistory.hpp"

namespace domain {

// SR1 Command 1: Reversible stock intake directly on Inventory.
// Undo validates availableStock >= quantity_ before calling deductAvailableStock.
class StockIntakeCommand : public ports::IAdminCommand {
public:
    StockIntakeCommand(Inventory& inventory, Sku sku, Quantity quantity);

    bool keepsPromise() const;
    std::string description() const override;
    void execute() override;
    void undo() override;

private:
    Inventory& inventory_;
    Sku sku_;
    Quantity quantity_;
};

// SR1 Command 2: Reversible product unit price change directly on Inventory.
class PriceChangeCommand : public ports::IAdminCommand {
public:
    PriceChangeCommand(Inventory& inventory, Sku sku, Money newPrice);

    bool keepsPromise() const;
    std::string description() const override;
    void execute() override;
    void undo() override;

private:
    Inventory& inventory_;
    Sku sku_;
    Money newPrice_;
    std::optional<Money> oldPrice_;
};

// SR1 Command 3: Reversible order dispatch priority adjustment via OrderService.
// Undo checks live order state and rejects safely if order is Shipped/Delivered/Cancelled/Expired.
class OrderPriorityChangeCommand : public ports::IAdminCommand {
public:
    OrderPriorityChangeCommand(OrderService& orderService, std::string orderId, int newPriorityScore);

    bool keepsPromise() const;
    std::string description() const override;
    void execute() override;
    void undo() override;

private:
    OrderService& orderService_;
    std::string orderId_;
    int newPriorityScore_;
    int oldPriorityScore_;
    bool hasExecutedOnce_;
};

}  // namespace domain

#endif  // DOMAIN_UNDO_COMMAND_HPP
