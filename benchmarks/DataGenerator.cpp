#include "benchmarks/DataGenerator.hpp"

#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>

namespace benchmarks {

namespace {

constexpr const char* kCategoryPrefixes[] = {
    "LAP", "MOU", "KEY", "MON", "CAM", "SSD", "RAM", "HUB", "MIC", "SPK"
};
constexpr const char* kCategoryNames[] = {
    "Laptop", "Mouse", "Keyboard", "Monitor", "Webcam",
    "NVMe SSD", "DDR5 RAM", "USB-C Hub", "Studio Mic", "Speaker"
};
constexpr const char* kOrderStatuses[] = {
    "Draft", "Confirmed", "Packed", "Shipped", "Delivered", "Cancelled"
};
constexpr const char* kMovementReasons[] = {
    "RESTOCK", "ORDER_RESERVE", "ORDER_COMMIT", "RESERVE_EXPIRE", "ADJUSTMENT"
};

std::string formatZeroPadded(std::size_t value, int width) {
    std::ostringstream oss;
    oss << std::setw(width) << std::setfill('0') << value;
    return oss.str();
}

}  // namespace

DataGenerator::DataGenerator(std::uint64_t seed) : seed_(seed) {}

std::vector<domain::ports::ProductRecord> DataGenerator::generateProducts(std::size_t count) const {
    std::mt19937_64 rng(seed_);
    std::uniform_int_distribution<std::int64_t> priceTierDist(50, 4500);  // x 10,000 VND
    std::uniform_int_distribution<int> stockDist(5, 500);

    std::vector<domain::ports::ProductRecord> products;
    products.reserve(count);

    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t catIdx = i % 10;
        const int physical = stockDist(rng);
        std::uniform_int_distribution<int> reserveDist(0, physical / 3);
        const int reserved = reserveDist(rng);

        domain::ports::ProductRecord rec;
        rec.sku = std::string(kCategoryPrefixes[catIdx]) + "-" + std::to_string(100000ULL + i);
        rec.name = std::string(kCategoryNames[catIdx]) + " Model #" + std::to_string(i + 1);
        rec.priceCents = priceTierDist(rng) * 10000LL;
        rec.currency = "VND";
        rec.physicalStock = physical;
        rec.reservedStock = reserved;
        products.push_back(std::move(rec));
    }
    return products;
}

std::vector<domain::ports::OrderRecord> DataGenerator::generateOrders(std::size_t count) const {
    std::mt19937_64 rng(seed_ ^ 0x9E3779B97F4A7C15ULL);
    std::uniform_int_distribution<std::size_t> customerDist(1, 20000);
    std::uniform_int_distribution<int> priorityDist(1, 100);
    std::uniform_int_distribution<std::int64_t> totalDist(10, 5000);  // x 10,000 VND
    std::uniform_int_distribution<std::size_t> statusDist(0, 5);
    std::uniform_int_distribution<std::int64_t> timeJitterDist(1, 30);

    std::vector<domain::ports::OrderRecord> orders;
    orders.reserve(count);

    std::int64_t currentEpoch = 1735689600LL;  // 2025-01-01T00:00:00Z
    for (std::size_t i = 0; i < count; ++i) {
        currentEpoch += timeJitterDist(rng);
        domain::ports::OrderRecord rec;
        rec.orderId = "ORD-" + formatZeroPadded(i + 1, 7);
        rec.customerId = "CUS-" + formatZeroPadded(customerDist(rng), 6);
        rec.createdAtEpoch = currentEpoch;
        rec.priority = priorityDist(rng);
        rec.totalCents = totalDist(rng) * 10000LL;
        rec.currency = "VND";
        rec.status = kOrderStatuses[statusDist(rng)];
        orders.push_back(std::move(rec));
    }
    return orders;
}

std::vector<StockMovementEvent> DataGenerator::generateStockMovements(
    std::size_t count,
    std::size_t skuPoolSize) const {
    if (skuPoolSize == 0) {
        throw std::invalid_argument("DataGenerator: skuPoolSize must be >= 1");
    }

    std::mt19937_64 rng(seed_ ^ 0xBF58476D1CE4E5B9ULL);
    std::uniform_int_distribution<std::size_t> skuDist(0, skuPoolSize - 1);
    std::uniform_int_distribution<int> qtyDist(1, 25);
    std::uniform_int_distribution<std::size_t> reasonDist(0, 4);

    std::vector<StockMovementEvent> events;
    events.reserve(count);

    std::int64_t ts = 1735689600LL;
    for (std::size_t i = 0; i < count; ++i) {
        ts += 2;
        const std::size_t skuIdx = skuDist(rng);
        const std::size_t reasonIdx = reasonDist(rng);
        const int mag = qtyDist(rng);
        const int signedDelta =
            (reasonIdx == 0 || reasonIdx == 3) ? mag : -mag;

        StockMovementEvent ev;
        ev.eventId = static_cast<std::int64_t>(i + 1);
        ev.timestampEpoch = ts;
        ev.sku = std::string(kCategoryPrefixes[skuIdx % 10]) + "-" +
                 std::to_string(100000ULL + skuIdx);
        ev.deltaQty = signedDelta;
        ev.reason = kMovementReasons[reasonIdx];
        events.push_back(std::move(ev));
    }
    return events;
}

std::vector<domain::ports::PolicyConfigRecord> DataGenerator::generateSamplePolicies() const {
    return {
        {"PROMO-10PCT", "percentage_discount", "percent", "10", ""},
        {"PROMO-50K", "fixed_discount", "amount", "50000", "300000"},
        {"PROMO-BULK5", "bulk_tier_discount", "min_items", "5", "15"},
        {"SHIP-STD", "flat_shipping", "fee", "30000", ""},
        {"SHIP-FREE500K", "free_shipping_threshold", "base_fee", "35000", "500000"}
    };
}

void DataGenerator::exportProductsCsv(const std::string& filePath, std::size_t count) const {
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("DataGenerator: failed to open output CSV: " + filePath);
    }
    const auto products = generateProducts(count);
    out << "sku,name,price_cents,currency,physical_stock,reserved_stock\n";
    for (const auto& p : products) {
        out << p.sku << ',' << p.name << ',' << p.priceCents << ',' << p.currency << ','
            << p.physicalStock << ',' << p.reservedStock << '\n';
    }
}

void DataGenerator::exportOrdersCsv(const std::string& filePath, std::size_t count) const {
    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("DataGenerator: failed to open output CSV: " + filePath);
    }
    const auto orders = generateOrders(count);
    out << "order_id,customer_id,created_at_epoch,priority,total_cents,currency,status\n";
    for (const auto& o : orders) {
        out << o.orderId << ',' << o.customerId << ',' << o.createdAtEpoch << ',' << o.priority
            << ',' << o.totalCents << ',' << o.currency << ',' << o.status << '\n';
    }
}

}  // namespace benchmarks
