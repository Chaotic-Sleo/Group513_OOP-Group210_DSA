#ifndef DOMAIN_PORTS_IRANGE_ANALYTICS_PORT_HPP
#define DOMAIN_PORTS_IRANGE_ANALYTICS_PORT_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "domain/ports/IOrderEventListener.hpp"

namespace domain::ports {

// Snapshot record transferred across Domain <-> DSA boundary for price-range filtering (MC2b).
struct PriceRangeItem {
    std::string sku;
    std::string name;
    std::int64_t priceCents = 0;
    int availableStock = 0;
};

// Snapshot record transferred across Domain <-> DSA boundary for time-range filtering (MC2b / SR3).
struct OrderTimeRecord {
    std::string orderId;
    std::int64_t createdAtEpoch = 0;
    std::int64_t revenueCents = 0;
    OrderStatus status = OrderStatus::Draft;
};

// Daily aggregated revenue point for range-sum queries (SR3).
struct DailyRevenuePoint {
    std::int64_t dayEpoch = 0;
    std::int64_t revenueCents = 0;
};

// Invariant: Pure abstract port separating Domain Core from sorted price-range DSA engines (MC2b).
// Returned items satisfy minPriceCents <= item.priceCents <= maxPriceCents in non-decreasing order.
class IProductPriceRangeIndex {
public:
    virtual ~IProductPriceRangeIndex() = default;

    virtual void bulkLoad(const std::vector<PriceRangeItem>& items) = 0;
    virtual std::vector<PriceRangeItem> queryByPriceRange(std::int64_t minPriceCents,
                                                          std::int64_t maxPriceCents) const = 0;
    virtual std::size_t size() const = 0;
};

// Invariant: Pure abstract port separating Domain Core from sorted time-range DSA engines (MC2b).
// Returned records satisfy startEpoch <= record.createdAtEpoch <= endEpoch in non-decreasing order.
class IOrderTimeRangeIndex {
public:
    virtual ~IOrderTimeRangeIndex() = default;

    virtual void bulkLoad(const std::vector<OrderTimeRecord>& records) = 0;
    virtual std::vector<OrderTimeRecord> queryByTimeRange(std::int64_t startEpoch,
                                                          std::int64_t endEpoch) const = 0;
    virtual std::size_t size() const = 0;
};

// Invariant: Pure abstract port separating Domain Core from range-revenue aggregation engines (SR3).
// queryTotalRevenue(start, end) returns 0 when empty or start > end.
class IRevenueRangeQuery {
public:
    virtual ~IRevenueRangeQuery() = default;

    virtual void build(const std::vector<DailyRevenuePoint>& points) = 0;
    virtual std::int64_t queryTotalRevenue(std::int64_t startEpoch,
                                           std::int64_t endEpoch) const = 0;
    virtual std::size_t bucketCount() const = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IRANGE_ANALYTICS_PORT_HPP
