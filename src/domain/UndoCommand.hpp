#ifndef DOMAIN_UNDO_COMMAND_HPP
#define DOMAIN_UNDO_COMMAND_HPP

#include <cstdint>
#include <string>

#include "domain/OrderService.hpp"
#include "domain/ports/ICommandHistory.hpp"
#include "domain/ports/IInventoryPort.hpp"

namespace domain {

// SR1 Command 1: Reversible stock intake.
// Undo checks live availableStock >= quantity_ so reserved stock can never be stolen.
class StockIntakeCommand : public ports::IAdminCommand {
public:
    StockIntakeCommand(ports::IInventoryPort& inventory, std::string sku, std::int64_t quantity);

    bool keepsPromise() const;
    std::string description() const override;
    void execute() override;
    void undo() override;

private:
    ports::IInventoryPort& inventory_;
    std::string sku_;
    std::int64_t quantity_;
};

// SR1 Command 2: Reversible product unit price update.
class PriceChangeCommand : public ports::IAdminCommand {
public:
    PriceChangeCommand(ports::IInventoryPort& inventory, std::string sku, std::int64_t newPriceCents);

    bool keepsPromise() const;
    std::string description() const override;
    void execute() override;
    void undo() override;

private:
    ports::IInventoryPort& inventory_;
    std::string sku_;
    std::int64_t newPriceCents_;
    std::int64_t oldPriceCents_;
    bool hasExecutedOnce_;
};

// SR1 Command 3: Reversible order dispatch priority adjustment.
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
