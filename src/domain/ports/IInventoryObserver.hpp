#ifndef DOMAIN_PORTS_IINVENTORY_OBSERVER_HPP
#define DOMAIN_PORTS_IINVENTORY_OBSERVER_HPP

#include <cassert>
#include <stdexcept>
#include <string>

namespace domain::ports {

// Invariant: !sku_.empty() && availableQty_ >= 0 && threshold_ >= minThreshold.
class LowStockEvent {
public:
    static constexpr int minThreshold = 1;

    LowStockEvent(const std::string& sku, int availableQty, int threshold)
        : sku_(sku), availableQty_(availableQty), threshold_(threshold) {
        if (sku_.empty()) {
            throw std::invalid_argument("SKU cannot be empty");
        }
        if (availableQty_ < 0) {
            throw std::invalid_argument("Available quantity cannot be negative");
        }
        if (threshold_ < minThreshold) {
            throw std::invalid_argument("Low-stock threshold must be >= 1");
        }
        assert(keepsPromise());
    }

    bool keepsPromise() const {
        return !sku_.empty() && availableQty_ >= 0 && threshold_ >= minThreshold;
    }

    const std::string& sku() const { return sku_; }
    int availableQty() const { return availableQty_; }
    int threshold() const { return threshold_; }

private:
    std::string sku_;
    int availableQty_;
    int threshold_;
};

// Free-function operators: reuse public getters without needing friend.
inline bool operator==(const LowStockEvent& lhs, const LowStockEvent& rhs) {
    return lhs.sku() == rhs.sku() && lhs.availableQty() == rhs.availableQty() && lhs.threshold() == rhs.threshold();
}

inline bool operator!=(const LowStockEvent& lhs, const LowStockEvent& rhs) {
    return !(lhs == rhs);
}

// Invariant: Pure abstract observer notified when product stock reaches a low threshold.
class IInventoryObserver {
public:
    virtual ~IInventoryObserver() = default;
    virtual void onLowStock(const LowStockEvent& event) = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IINVENTORY_OBSERVER_HPP
