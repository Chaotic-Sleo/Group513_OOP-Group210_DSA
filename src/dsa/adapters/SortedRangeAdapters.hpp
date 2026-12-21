#ifndef DSA_ADAPTERS_SORTED_RANGE_ADAPTERS_HPP
#define DSA_ADAPTERS_SORTED_RANGE_ADAPTERS_HPP

/*
 * ============================================================================
 * DSA Adapters: Bridging MC2b / SR3 Engines to Domain Ports
 * ============================================================================
 * Access Pattern : Implements domain::ports::{IProductPriceRangeIndex,
 *                  IOrderTimeRangeIndex, IRevenueRangeQuery} using from-scratch
 *                  dsa::mergeSort, dsa::queryClosedRange, and dsa::PrefixSum.
 * Time Complexity:
 *   - bulkLoad / build      : O(N log N)
 *   - queryByPriceRange     : O(log N + M)
 *   - queryByTimeRange      : O(log N + M)
 *   - queryTotalRevenue     : O(log K) (O(1) prefix difference after binary search)
 * Auxiliary Space: O(N) for sorted snapshots; O(K) for PrefixSum buckets.
 * ============================================================================
 */

#include <cstddef>
#include <cstdint>
#include <vector>

#include "domain/ports/IRangeAnalyticsPort.hpp"
#include "dsa/BinarySearchRange.hpp"
#include "dsa/MergeSort.hpp"
#include "dsa/PrefixSum.hpp"

namespace dsa::adapters {

class SortedProductPriceIndex final : public domain::ports::IProductPriceRangeIndex {
public:
    void bulkLoad(const std::vector<domain::ports::PriceRangeItem>& items) override {
        sorted_ = items;
        mergeSort(sorted_, [](const domain::ports::PriceRangeItem& a,
                              const domain::ports::PriceRangeItem& b) {
            return a.priceCents < b.priceCents;
        });
    }

    std::vector<domain::ports::PriceRangeItem> queryByPriceRange(
        std::int64_t minPriceCents,
        std::int64_t maxPriceCents) const override {
        return queryClosedRange(
            sorted_,
            minPriceCents,
            maxPriceCents,
            [](const domain::ports::PriceRangeItem& item) { return item.priceCents; });
    }

    std::size_t size() const override { return sorted_.size(); }

private:
    std::vector<domain::ports::PriceRangeItem> sorted_;
};

class SortedOrderTimeIndex final : public domain::ports::IOrderTimeRangeIndex {
public:
    void bulkLoad(const std::vector<domain::ports::OrderTimeRecord>& records) override {
        sorted_ = records;
        mergeSort(sorted_, [](const domain::ports::OrderTimeRecord& a,
                              const domain::ports::OrderTimeRecord& b) {
            return a.createdAtEpoch < b.createdAtEpoch;
        });
    }

    std::vector<domain::ports::OrderTimeRecord> queryByTimeRange(
        std::int64_t startEpoch,
        std::int64_t endEpoch) const override {
        return queryClosedRange(
            sorted_,
            startEpoch,
            endEpoch,
            [](const domain::ports::OrderTimeRecord& rec) { return rec.createdAtEpoch; });
    }

    std::size_t size() const override { return sorted_.size(); }

private:
    std::vector<domain::ports::OrderTimeRecord> sorted_;
};

class PrefixSumRevenueAdapter final : public domain::ports::IRevenueRangeQuery {
public:
    void build(const std::vector<domain::ports::DailyRevenuePoint>& points) override {
        std::vector<RevenueBucket> buckets;
        buckets.reserve(points.size());
        for (const auto& pt : points) {
            buckets.push_back({pt.dayEpoch, pt.revenueCents});
        }
        prefixSum_.buildFromUnsorted(buckets);
    }

    std::int64_t queryTotalRevenue(std::int64_t startEpoch,
                                   std::int64_t endEpoch) const override {
        return prefixSum_.queryKeyRange(startEpoch, endEpoch);
    }

    std::size_t bucketCount() const override { return prefixSum_.size(); }

private:
    PrefixSum prefixSum_;
};

}  // namespace dsa::adapters

#endif  // DSA_ADAPTERS_SORTED_RANGE_ADAPTERS_HPP
