#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "domain/Money.hpp"
#include "domain/Product.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "domain/ports/IProductIndex.hpp"
#include "domain/ports/ISkuFrequencyCounter.hpp"

namespace domain {

struct ProductImportRow {
    std::string rawSku;
    std::string name;
    long long unitPriceAmount;
    std::string currency;
    long long initialStock;
};

struct BatchImportReport {
    std::size_t totalRows = 0;
    std::size_t acceptedCount = 0;
    std::size_t duplicateCount = 0;
    std::size_t intraBatchDuplicateCount = 0;
    std::size_t existingInventoryConflictCount = 0;
    std::size_t invalidCount = 0;
    std::vector<ports::SkuFrequencyEntry> duplicateFrequencies;
};

// Invariant: Owns a non-null IProductIndex; enforces unique SKUs and product stock invariants
// across all mutations; refuses removal of products with active reservations.
class Inventory {
public:
    explicit Inventory(std::unique_ptr<ports::IProductIndex> index);

    void addProduct(Product product);
    const Product* findProduct(const Sku& sku) const;
    const Product& requireProduct(const Sku& sku) const;
    bool contains(const Sku& sku) const;
    std::size_t productCount() const;

    void removeProduct(const Sku& sku);
    void restock(const Sku& sku, Quantity qty);
    void deductAvailableStock(const Sku& sku, Quantity qty);  // [Hao integration]: Unreserved stock rollback for SR1 Undo.
    void reserveStock(const Sku& sku, Quantity qty);
    void releaseReservation(const Sku& sku, Quantity qty);
    void commitReservation(const Sku& sku, Quantity qty);
    void updatePrice(const Sku& sku, Money newPrice);

    // SR2 Skip-and-Report batch reconciliation: never aborts the whole batch on duplicate/invalid rows.
    BatchImportReport importBatch(
        const std::vector<ProductImportRow>& rows,
        ports::ISkuFrequencyCounter& counter);

private:
    bool keepsPromise() const;
    Product& requireMutableProduct(const Sku& sku);

    std::unique_ptr<ports::IProductIndex> index_;
};

}  // namespace domain
