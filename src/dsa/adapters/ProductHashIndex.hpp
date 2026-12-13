#pragma once

#include <cstddef>
#include <utility>

#include "domain/ports/IProductIndex.hpp"
#include "dsa/HashTable.hpp"
#include "dsa/adapters/SkuHasher.hpp"

namespace dsa::adapters {

class ProductHashIndex final : public domain::ports::IProductIndex {
public:
    explicit ProductHashIndex(std::size_t initialCapacity = dsa::HashTable<domain::Sku, domain::Product, SkuHasher>::kDefaultCapacity)
        : table_(initialCapacity) {}

    bool insert(domain::Product product) override {
        const domain::Sku key = product.sku();
        return table_.insert(key, std::move(product));
    }

    const domain::Product* find(const domain::Sku& sku) const override {
        return table_.find(sku);
    }

    domain::Product* findMutable(const domain::Sku& sku) override {
        return table_.find(sku);
    }

    bool contains(const domain::Sku& sku) const override {
        return table_.contains(sku);
    }

    bool remove(const domain::Sku& sku) override {
        return table_.remove(sku);
    }

    std::size_t size() const override {
        return table_.size();
    }

    void reserve(std::size_t expectedProducts) {
        table_.reserve(expectedProducts);
    }

    const dsa::HashTable<domain::Sku, domain::Product, SkuHasher>& rawTable() const noexcept {
        return table_;
    }

private:
    dsa::HashTable<domain::Sku, domain::Product, SkuHasher> table_;
};

}  // namespace dsa::adapters
