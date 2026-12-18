#ifndef DOMAIN_PORTS_IINVENTORY_PORT_HPP
#define DOMAIN_PORTS_IINVENTORY_PORT_HPP

#include <cstdint>
#include <string>

namespace domain::ports {

// Invariant: Pure abstract port representing stock & unit price operations needed by
// OrderService and SR1 UndoCommands on the standalone feat/hao_pre branch.
class IInventoryPort {
public:
    virtual ~IInventoryPort() = default;

    virtual bool exists(const std::string& sku) const = 0;
    virtual std::int64_t unitPriceCents(const std::string& sku) const = 0;
    virtual std::int64_t availableStock(const std::string& sku) const = 0;

    virtual void restock(const std::string& sku, std::int64_t qty) = 0;
    virtual void deductAvailableStock(const std::string& sku, std::int64_t qty) = 0;
    virtual void reserveStock(const std::string& sku, std::int64_t qty) = 0;
    virtual void releaseReservation(const std::string& sku, std::int64_t qty) = 0;
    virtual void commitReservation(const std::string& sku, std::int64_t qty) = 0;
    virtual void updateUnitPrice(const std::string& sku, std::int64_t newPriceCents) = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IINVENTORY_PORT_HPP
