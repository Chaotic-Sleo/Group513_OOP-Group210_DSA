#pragma once

#include <cstddef>
#include <vector>

#include "domain/ports/ISkuFrequencyCounter.hpp"

namespace tests::fakes {

// Hand-written in-memory fake frequency counter for OOP unit testing.
class FakeSkuFrequencyCounter final : public domain::ports::ISkuFrequencyCounter {
public:
    std::size_t increment(const domain::Sku& sku) override {
        ++incrementCalls;
        for (domain::ports::SkuFrequencyEntry& entry : entries_) {
            if (entry.sku == sku) {
                ++entry.count;
                return entry.count;
            }
        }
        entries_.push_back(domain::ports::SkuFrequencyEntry{sku, 1U});
        return 1U;
    }

    std::size_t countOf(const domain::Sku& sku) const override {
        for (const domain::ports::SkuFrequencyEntry& entry : entries_) {
            if (entry.sku == sku) {
                return entry.count;
            }
        }
        return 0U;
    }

    void clear() override {
        ++clearCalls;
        entries_.clear();
    }

    std::vector<domain::ports::SkuFrequencyEntry> entriesWithCountAtLeast(
        std::size_t minCount) const override {
        std::vector<domain::ports::SkuFrequencyEntry> out;
        for (const domain::ports::SkuFrequencyEntry& entry : entries_) {
            if (entry.count >= minCount) {
                out.push_back(entry);
            }
        }
        return out;
    }

    std::size_t incrementCalls = 0;
    std::size_t clearCalls = 0;

private:
    std::vector<domain::ports::SkuFrequencyEntry> entries_;
};

}  // namespace tests::fakes
