#include "domain/Product.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace domain {

namespace {

bool isAsciiSpace(char ch) noexcept {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}

}  // namespace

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
      unitPrice_(unitPrice),
      physicalStock_(initialPhysicalStock),
      reservedStock_(0) {}

const Sku& Product::sku() const noexcept {
    return sku_;
}

const std::string& Product::name() const noexcept {
    return name_;
}

const Money& Product::unitPrice() const noexcept {
    return unitPrice_;
}

const Quantity& Product::physicalStock() const noexcept {
    return physicalStock_;
}

const Quantity& Product::reservedStock() const noexcept {
    return reservedStock_;
}

Quantity Product::availableStock() const {
    return physicalStock_.subtract(reservedStock_);
}

void Product::restock(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Restock quantity must be positive");
    }
    physicalStock_ = physicalStock_.add(qty);
}

void Product::reserve(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Reserve quantity must be positive");
    }
    const Quantity available = availableStock();
    if (qty > available) {
        throw std::domain_error("Insufficient available stock to reserve");
    }
    reservedStock_ = reservedStock_.add(qty);
}

void Product::releaseReservation(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Release quantity must be positive");
    }
    if (qty > reservedStock_) {
        throw std::domain_error("Cannot release more stock than currently reserved");
    }
    reservedStock_ = reservedStock_.subtract(qty);
}

void Product::commitReservation(Quantity qty) {
    if (qty.isZero()) {
        throw std::invalid_argument("Commit quantity must be positive");
    }
    if (qty > reservedStock_) {
        throw std::domain_error("Cannot commit more stock than currently reserved");
    }
    const Quantity nextReserved = reservedStock_.subtract(qty);
    const Quantity nextPhysical = physicalStock_.subtract(qty);
    reservedStock_ = nextReserved;
    physicalStock_ = nextPhysical;
}

void Product::updateUnitPrice(Money newPrice) {
    if (newPrice.currency() != unitPrice_.currency()) {
        throw std::invalid_argument("Cannot change product price currency");
    }
    unitPrice_ = newPrice;
}

void Product::rename(std::string newName) {
    name_ = normalizeName(std::move(newName));
}

}  // namespace domain
