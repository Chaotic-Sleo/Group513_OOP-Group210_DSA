#ifndef BENCHMARKS_DATA_GENERATOR_HPP
#define BENCHMARKS_DATA_GENERATOR_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "domain/ports/IPersistence.hpp"

namespace benchmarks {

// Deterministic stock movement event for SR5 CircularBuffer & audit log benchmarks.
struct StockMovementEvent {
    std::int64_t eventId = 0;
    std::int64_t timestampEpoch = 0;
    std::string sku;
    int deltaQty = 0;
    std::string reason;
};

// Reproducible synthetic dataset generator (seed-controlled) supporting 10k, 50k, 100k+ scales.
class DataGenerator {
public:
    explicit DataGenerator(std::uint64_t seed = 42ULL);

    std::vector<domain::ports::ProductRecord> generateProducts(std::size_t count) const;
    std::vector<domain::ports::OrderRecord> generateOrders(std::size_t count) const;
    std::vector<StockMovementEvent> generateStockMovements(std::size_t count,
                                                           std::size_t skuPoolSize = 10000) const;
    std::vector<domain::ports::PolicyConfigRecord> generateSamplePolicies() const;

    void exportProductsCsv(const std::string& filePath, std::size_t count) const;
    void exportOrdersCsv(const std::string& filePath, std::size_t count) const;

    std::uint64_t seed() const { return seed_; }

private:
    std::uint64_t seed_;
};

}  // namespace benchmarks

#endif  // BENCHMARKS_DATA_GENERATOR_HPP
