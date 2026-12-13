#pragma once

#include <cstddef>
#include <vector>

#include "domain/ports/ISkuFrequencyCounter.hpp"
#include "dsa/HashTable.hpp"
#include "dsa/adapters/SkuHasher.hpp"

namespace dsa::adapters {

class HashSkuFrequencyCounter final : public domain::ports::ISkuFrequencyCounter {
public:
    explicit HashSkuFrequencyCounter(
        std::size_t initialCapacity = dsa::HashTable<domain::Sku, std::size_t, SkuHasher>::kDefaultCapacity)
        : counts_(initialCapacity) {}

    std::size_t increment(const domain::Sku& sku) override {
        std::size_t* existing = counts_.find(sku);
        if (existing != nullptr) {
            ++(*existing);
            return *existing;
        }
        counts_.insert(sku, 1U);
        return 1U;
    }

    std::size_t countOf(const domain::Sku& sku) const override {
        const std::size_t* existing = counts_.find(sku);
        return existing == nullptr ? 0U : *existing;
    }

    void clear() override {
        counts_.clear();
    }

    std::vector<domain::ports::SkuFrequencyEntry> entriesWithCountAtLeast(
        std::size_t minCount) const override {
        std::vector<domain::ports::SkuFrequencyEntry> result;
        counts_.forEach([&](const domain::Sku& sku, std::size_t count) {
            if (count >= minCount) {
                result.push_back(domain::ports::SkuFrequencyEntry{sku, count});
            }
        });
        return result;
    }

    void reserve(std::size_t expectedKeys) {
        counts_.reserve(expectedKeys);
    }

private:
    dsa::HashTable<domain::Sku, std::size_t, SkuHasher> counts_;
};

}  // namespace dsa::adapters
