#include "domain/Inventory.hpp"

#include <stdexcept>
#include <utility>

namespace domain {

Inventory::Inventory(std::unique_ptr<ports::IProductIndex> index) : index_(std::move(index)) {
    if (!index_) {
        throw std::invalid_argument("Inventory requires a non-null IProductIndex");
    }
}

void Inventory::addProduct(Product product) {
    if (!index_->insert(std::move(product))) {
        throw std::invalid_argument("Product with duplicate SKU already exists in inventory");
    }
}

const Product* Inventory::findProduct(const Sku& sku) const {
    return index_->find(sku);
}

const Product& Inventory::requireProduct(const Sku& sku) const {
    const Product* found = index_->find(sku);
    if (found == nullptr) {
        throw std::out_of_range("Product SKU not found in inventory");
    }
    return *found;
}

bool Inventory::contains(const Sku& sku) const {
    return index_->contains(sku);
}

std::size_t Inventory::productCount() const {
    return index_->size();
}

void Inventory::removeProduct(const Sku& sku) {
    const Product& existing = requireProduct(sku);
    if (!existing.reservedStock().isZero()) {
        throw std::domain_error("Cannot remove product with active stock reservations");
    }
    if (!index_->remove(sku)) {
        throw std::out_of_range("Product SKU not found in inventory");
    }
}

void Inventory::restock(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).restock(qty);
}

void Inventory::reserveStock(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).reserve(qty);
}

void Inventory::releaseReservation(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).releaseReservation(qty);
}

void Inventory::commitReservation(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).commitReservation(qty);
}

void Inventory::updatePrice(const Sku& sku, Money newPrice) {
    requireMutableProduct(sku).updateUnitPrice(newPrice);
}

BatchImportReport Inventory::importBatch(
    const std::vector<ProductImportRow>& rows,
    ports::ISkuFrequencyCounter& counter) {
    counter.clear();

    BatchImportReport report;
    report.totalRows = rows.size();

    for (const ProductImportRow& row : rows) {
        try {
            Sku sku(row.rawSku);
            Money unitPrice(row.unitPriceAmount, row.currency);
            Quantity initialStock(row.initialStock);
            Product candidate(sku, row.name, unitPrice, initialStock);

            const std::size_t batchSeen = counter.increment(candidate.sku());
            if (index_->contains(candidate.sku())) {
                ++report.duplicateCount;
                if (batchSeen >= 2) {
                    ++report.intraBatchDuplicateCount;
                } else {
                    ++report.existingInventoryConflictCount;
                }
                continue;
            }

            if (index_->insert(std::move(candidate))) {
                ++report.acceptedCount;
            } else {
                ++report.duplicateCount;
                ++report.existingInventoryConflictCount;
            }
        } catch (const std::invalid_argument&) {
            ++report.invalidCount;
        } catch (const std::domain_error&) {
            ++report.invalidCount;
        }
    }

    report.duplicateFrequencies = counter.entriesWithCountAtLeast(2);
    return report;
}

Product& Inventory::requireMutableProduct(const Sku& sku) {
    Product* found = index_->findMutable(sku);
    if (found == nullptr) {
        throw std::out_of_range("Product SKU not found in inventory");
    }
    return *found;
}

}  // namespace domain
