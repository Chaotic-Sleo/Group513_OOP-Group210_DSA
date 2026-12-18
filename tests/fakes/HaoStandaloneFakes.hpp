#ifndef TESTS_FAKES_HAO_STANDALONE_FAKES_HPP
#define TESTS_FAKES_HAO_STANDALONE_FAKES_HPP

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "domain/ports/IAuditLogger.hpp"
#include "domain/ports/IClock.hpp"
#include "domain/ports/IInventoryPort.hpp"
#include "domain/ports/IOrderEventListener.hpp"
#include "domain/ports/IPricingPolicy.hpp"

namespace tests::fakes {

class FakeClock : public domain::ports::IClock {
public:
    explicit FakeClock(std::int64_t initialEpoch = 1700000000) : now_(initialEpoch) {}

    std::int64_t nowEpochSeconds() const override { return now_; }
    void advanceSeconds(std::int64_t delta) { now_ += delta; }
    void setEpochSeconds(std::int64_t epoch) { now_ = epoch; }

private:
    std::int64_t now_;
};

class SpyAuditLogger : public domain::ports::IAuditLogger {
public:
    void record(const domain::ports::AuditEntry& entry) override {
        entries_.push_back(entry);
    }
    void flush() override { ++flushCount_; }

    const std::vector<domain::ports::AuditEntry>& entries() const { return entries_; }
    int flushCount() const { return flushCount_; }

    std::size_t countAction(const std::string& action) const {
        std::size_t total = 0;
        for (const auto& entry : entries_) {
            if (entry.action() == action) {
                ++total;
            }
        }
        return total;
    }

private:
    std::vector<domain::ports::AuditEntry> entries_;
    int flushCount_ = 0;
};

class SpyOrderListener : public domain::ports::IOrderEventListener {
public:
    void onOrderStatusChanged(const domain::ports::OrderEvent& event) override {
        events_.push_back(event);
    }

    const std::vector<domain::ports::OrderEvent>& events() const { return events_; }

private:
    std::vector<domain::ports::OrderEvent> events_;
};

class FakeInventory : public domain::ports::IInventoryPort {
public:
    struct ItemState {
        std::int64_t unitPriceCents = 0;
        std::int64_t physicalStock = 0;
        std::int64_t reservedStock = 0;
    };

    void seedItem(const std::string& sku, std::int64_t unitPriceCents, std::int64_t initialStock) {
        if (sku.empty() || unitPriceCents < 0 || initialStock < 0) {
            throw std::invalid_argument("Invalid seed item");
        }
        items_[sku] = ItemState{unitPriceCents, initialStock, 0};
    }

    bool exists(const std::string& sku) const override {
        return items_.find(sku) != items_.end();
    }

    std::int64_t unitPriceCents(const std::string& sku) const override {
        return requireItem(sku).unitPriceCents;
    }

    std::int64_t availableStock(const std::string& sku) const override {
        const ItemState& s = requireItem(sku);
        return s.physicalStock - s.reservedStock;
    }

    std::int64_t physicalStock(const std::string& sku) const {
        return requireItem(sku).physicalStock;
    }

    std::int64_t reservedStock(const std::string& sku) const {
        return requireItem(sku).reservedStock;
    }

    void restock(const std::string& sku, std::int64_t qty) override {
        if (qty <= 0) {
            throw std::invalid_argument("restock qty must be positive");
        }
        requireMutable(sku).physicalStock += qty;
    }

    void deductAvailableStock(const std::string& sku, std::int64_t qty) override {
        ItemState& s = requireMutable(sku);
        if (qty <= 0 || qty > (s.physicalStock - s.reservedStock)) {
            throw std::logic_error("Cannot deduct beyond available stock");
        }
        s.physicalStock -= qty;
    }

    void reserveStock(const std::string& sku, std::int64_t qty) override {
        ItemState& s = requireMutable(sku);
        if (qty <= 0 || qty > (s.physicalStock - s.reservedStock)) {
            throw std::logic_error("Insufficient available stock to reserve");
        }
        s.reservedStock += qty;
    }

    void releaseReservation(const std::string& sku, std::int64_t qty) override {
        ItemState& s = requireMutable(sku);
        if (qty <= 0 || qty > s.reservedStock) {
            throw std::logic_error("Cannot release more than reserved");
        }
        s.reservedStock -= qty;
    }

    void commitReservation(const std::string& sku, std::int64_t qty) override {
        ItemState& s = requireMutable(sku);
        if (qty <= 0 || qty > s.reservedStock || qty > s.physicalStock) {
            throw std::logic_error("Cannot commit invalid reservation qty");
        }
        s.reservedStock -= qty;
        s.physicalStock -= qty;
    }

    void updateUnitPrice(const std::string& sku, std::int64_t newPriceCents) override {
        if (newPriceCents < 0) {
            throw std::invalid_argument("Unit price cannot be negative");
        }
        requireMutable(sku).unitPriceCents = newPriceCents;
    }

private:
    const ItemState& requireItem(const std::string& sku) const {
        auto it = items_.find(sku);
        if (it == items_.end()) {
            throw std::out_of_range("SKU not found: " + sku);
        }
        return it->second;
    }

    ItemState& requireMutable(const std::string& sku) {
        auto it = items_.find(sku);
        if (it == items_.end()) {
            throw std::out_of_range("SKU not found: " + sku);
        }
        return it->second;
    }

    std::unordered_map<std::string, ItemState> items_;
};

class FlatDiscountPromoPolicy : public domain::ports::IPricingPolicy {
public:
    FlatDiscountPromoPolicy(std::string id, std::int64_t discountCents)
        : id_(std::move(id)), discountCents_(discountCents) {}

    const std::string& policyId() const override { return id_; }
    domain::ports::PolicyCategory category() const override {
        return domain::ports::PolicyCategory::Promotion;
    }
    std::string describe() const override { return "FlatDiscount"; }
    std::int64_t calculateAmountCents(std::int64_t subtotalCents, int) const override {
        return std::min(subtotalCents, discountCents_);
    }

private:
    std::string id_;
    std::int64_t discountCents_;
};

class FlatShippingPolicy : public domain::ports::IPricingPolicy {
public:
    FlatShippingPolicy(std::string id, std::int64_t feeCents)
        : id_(std::move(id)), feeCents_(feeCents) {}

    const std::string& policyId() const override { return id_; }
    domain::ports::PolicyCategory category() const override {
        return domain::ports::PolicyCategory::Shipping;
    }
    std::string describe() const override { return "FlatShipping"; }
    std::int64_t calculateAmountCents(std::int64_t, int) const override {
        return feeCents_;
    }

private:
    std::string id_;
    std::int64_t feeCents_;
};

}  // namespace tests::fakes

#endif  // TESTS_FAKES_HAO_STANDALONE_FAKES_HPP
