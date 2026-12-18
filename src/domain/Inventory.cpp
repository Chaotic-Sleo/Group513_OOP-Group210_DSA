#include "domain/Inventory.hpp"

#include <cassert>
#include <stdexcept>
#include <utility>

namespace domain {

bool Inventory::keepsPromise() const {
    return index_ != nullptr;
}

Inventory::Inventory(std::unique_ptr<ports::IProductIndex> index) : index_(std::move(index)) {
    if (!index_) {
        throw std::invalid_argument("Inventory requires a non-null IProductIndex");
    }
    assert(keepsPromise());
}

void Inventory::addProduct(Product product) {
    if (!index_->insert(std::move(product))) {
        throw std::invalid_argument("Product with duplicate SKU already exists in inventory");
    }
    assert(keepsPromise());
}

const Product* Inventory::findProduct(const Sku& sku) const {
    return index_->find(sku);
}

const Product& Inventory::requireProduct(const Sku& sku) const {
    const Product* found = index_->find(sku);
    if (found == nullptr) {
        throw std::runtime_error("Product SKU not found in inventory");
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
        throw std::runtime_error("Cannot remove product with active stock reservations");
    }
    if (!index_->remove(sku)) {
        throw std::runtime_error("Product SKU not found in inventory");
    }
    assert(keepsPromise());
}

void Inventory::restock(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).restock(qty);
    assert(keepsPromise());
}

// [Hao integration]: Delegates unreserved physical deduction while preserving Inventory invariants.
void Inventory::deductAvailableStock(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).deductAvailableStock(qty);
    assert(keepsPromise());
}

void Inventory::reserveStock(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).reserve(qty);
    assert(keepsPromise());
}

void Inventory::releaseReservation(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).releaseReservation(qty);
    assert(keepsPromise());
}

void Inventory::commitReservation(const Sku& sku, Quantity qty) {
    requireMutableProduct(sku).commitReservation(qty);
    assert(keepsPromise());
}

void Inventory::updatePrice(const Sku& sku, Money newPrice) {
    requireMutableProduct(sku).updateUnitPrice(std::move(newPrice));
    assert(keepsPromise());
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
            Product candidate(std::move(sku), row.name, std::move(unitPrice), initialStock);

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
        } catch (const std::runtime_error&) {
            ++report.invalidCount;
        }
    }

    report.duplicateFrequencies = counter.entriesWithCountAtLeast(2);
    assert(keepsPromise());
    return report;
}

Product& Inventory::requireMutableProduct(const Sku& sku) {
    Product* found = index_->findMutable(sku);
    if (found == nullptr) {
        throw std::runtime_error("Product SKU not found in inventory");
    }
    return *found;
}

}  // namespace domain
