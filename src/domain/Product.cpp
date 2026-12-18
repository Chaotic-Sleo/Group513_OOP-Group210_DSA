#include "domain/Product.hpp"

#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace domain {

namespace {

bool isAsciiSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

}  // namespace

bool Product::keepsPromise() const {
    return !name_.empty() && physicalStock_ >= reservedStock_;
}

std::string Product::normalizeName(std::string raw) {
    std::size_t start = 0;
    while (start < raw.size() && isAsciiSpace(raw[start])) {
        ++start;
    }
    std::size_t end = raw.size();
    while (end > start && isAsciiSpace(raw[end - 1])) {
        --end;
    }
    if (start >= end) {
        throw std::invalid_argument("Product name cannot be empty");
    }
    return raw.substr(start, end - start);
}

Product::Product(Sku sku, std::string name, Money unitPrice, Quantity initialPhysicalStock)
    : sku_(std::move(sku)),
      name_(normalizeName(std::move(name))),
      unitPrice_(std::move(unitPrice)),
      physicalStock_(initialPhysicalStock),
      reservedStock_(0) {
    assert(keepsPromise());
}

const Sku& Product::sku() const {
    return sku_;
}

const std::string& Product::name() const {
    return name_;
}

const Money& Product::unitPrice() const {
    return unitPrice_;
}

const Quantity& Product::physicalStock() const {
    return physicalStock_;
}

const Quantity& Product::reservedStock() const {
    return reservedStock_;
}

Quantity Product::availableStock() const {
    return physicalStock_ - reservedStock_;
}

void Product::restock(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Restock quantity must be positive");
    }
    physicalStock_ = physicalStock_ + qty;
    assert(keepsPromise());
}

// [Hao integration]: Deducts unreserved physical stock safely for SR1 StockIntakeCommand::undo().
void Product::deductAvailableStock(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Deduct quantity must be positive");
    }
    if (qty > availableStock()) {
        throw std::runtime_error("Insufficient available stock to deduct");
    }
    physicalStock_ = physicalStock_ - qty;
    assert(keepsPromise());
}

void Product::reserve(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Reserve quantity must be positive");
    }
    const Quantity available = availableStock();
    if (qty > available) {
        throw std::runtime_error("Insufficient available stock to reserve");
    }
    reservedStock_ = reservedStock_ + qty;
    assert(keepsPromise());
}

void Product::releaseReservation(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Release quantity must be positive");
    }
    if (qty > reservedStock_) {
        throw std::runtime_error("Cannot release more stock than currently reserved");
    }
    reservedStock_ = reservedStock_ - qty;
    assert(keepsPromise());
}

void Product::commitReservation(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Commit quantity must be positive");
    }
    if (qty > reservedStock_) {
        throw std::runtime_error("Cannot commit more stock than currently reserved");
    }
    const Quantity nextReserved = reservedStock_ - qty;
    const Quantity nextPhysical = physicalStock_ - qty;
    reservedStock_ = nextReserved;
    physicalStock_ = nextPhysical;
    assert(keepsPromise());
}

void Product::updateUnitPrice(Money newPrice) {
    if (newPrice.currency() != unitPrice_.currency()) {
        throw std::invalid_argument("Cannot change product price currency");
    }
    unitPrice_ = std::move(newPrice);
    assert(keepsPromise());
}

void Product::rename(std::string newName) {
    name_ = normalizeName(std::move(newName));
    assert(keepsPromise());
}

}  // namespace domain
