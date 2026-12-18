#pragma once

#include <string>

#include "domain/Money.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"

namespace domain {

// Invariant: physicalStock_ >= reservedStock_ >= 0; name_ is non-empty trimmed;
// unitPrice_ is valid Money; sku_ is immutable valid Sku.
class Product {
public:
    Product(Sku sku, std::string name, Money unitPrice, Quantity initialPhysicalStock);

    const Sku& sku() const;
    const std::string& name() const;
    const Money& unitPrice() const;
    const Quantity& physicalStock() const;
    const Quantity& reservedStock() const;
    Quantity availableStock() const;

    void restock(Quantity qty);
    void deductAvailableStock(Quantity qty);  // [Hao integration]: Safe unreserved deduction for SR1 Undo.
    void reserve(Quantity qty);
    void releaseReservation(Quantity qty);
    void commitReservation(Quantity qty);
    void updateUnitPrice(Money newPrice);
    void rename(std::string newName);

private:
    bool keepsPromise() const;
    static std::string normalizeName(std::string raw);

    Sku sku_;
    std::string name_;
    Money unitPrice_;
    Quantity physicalStock_;
    Quantity reservedStock_;
};

}  // namespace domain
