#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include "domain/ports/IProductIndex.hpp"

namespace tests::fakes {

// Hand-written in-memory fake for OOP unit testing without touching src/dsa/.
class FakeProductIndex final : public domain::ports::IProductIndex {
public:
    bool insert(domain::Product product) override {
        ++insertCalls;
        for (const domain::Product& existing : items_) {
            if (existing.sku() == product.sku()) {
                return false;
            }
        }
        items_.push_back(std::move(product));
        return true;
    }

    const domain::Product* find(const domain::Sku& sku) const override {
        ++findCalls;
        for (const domain::Product& existing : items_) {
            if (existing.sku() == sku) {
                return &existing;
            }
        }
        return nullptr;
    }

    domain::Product* findMutable(const domain::Sku& sku) override {
        ++findCalls;
        for (domain::Product& existing : items_) {
            if (existing.sku() == sku) {
                return &existing;
            }
        }
        return nullptr;
    }

    bool contains(const domain::Sku& sku) const override {
        ++containsCalls;
        for (const domain::Product& existing : items_) {
            if (existing.sku() == sku) {
                return true;
            }
        }
        return false;
    }

    bool remove(const domain::Sku& sku) override {
        ++removeCalls;
        for (std::size_t i = 0; i < items_.size(); ++i) {
            if (items_[i].sku() == sku) {
                items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }

    std::size_t size() const override {
        return items_.size();
    }

    mutable std::size_t insertCalls = 0;
    mutable std::size_t findCalls = 0;
    mutable std::size_t containsCalls = 0;
    mutable std::size_t removeCalls = 0;

private:
    std::vector<domain::Product> items_;
};

}  // namespace tests::fakes
