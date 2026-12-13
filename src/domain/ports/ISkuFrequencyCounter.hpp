#pragma once

#include <cstddef>
#include <vector>

#include "domain/Sku.hpp"

namespace domain::ports {

struct SkuFrequencyEntry {
    Sku sku;
    std::size_t count;
};

// Pure Abstract Interface for counting SKU frequencies during large-scale batch reconciliation.
class ISkuFrequencyCounter {
public:
    virtual ~ISkuFrequencyCounter() = default;

    virtual std::size_t increment(const Sku& sku) = 0;
    virtual std::size_t countOf(const Sku& sku) const = 0;
    virtual void clear() = 0;
    virtual std::vector<SkuFrequencyEntry> entriesWithCountAtLeast(std::size_t minCount) const = 0;
};

}  // namespace domain::ports
