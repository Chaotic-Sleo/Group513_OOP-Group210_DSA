#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "domain/Inventory.hpp"
#include "domain/Money.hpp"
#include "domain/Product.hpp"
#include "domain/Quantity.hpp"
#include "domain/Sku.hpp"
#include "dsa/HashTable.hpp"
#include "dsa/adapters/HashSkuFrequencyCounter.hpp"
#include "dsa/adapters/ProductHashIndex.hpp"
#include "dsa/adapters/SkuHasher.hpp"

namespace {

struct ScaleBenchmarkResult {
    std::size_t recordCount = 0;
    std::size_t queryCount = 0;
    double hashBulkLoadMs = 0.0;
    double hashLookupMs = 0.0;
    double linearLookupMs = 0.0;
    double speedup = 0.0;
    double sr2BatchDedupMs = 0.0;
    double hashLoadFactor = 0.0;
    std::size_t hashCapacity = 0;
    std::uint64_t checksum = 0;
};

std::vector<domain::Product> generateProducts(std::size_t count) {
    std::vector<domain::Product> products;
    products.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::string code = "SKU-" + std::to_string(1000000ULL + i);
        products.emplace_back(
            domain::Sku(code),
            "Catalog Item " + std::to_string(i),
            domain::Money(static_cast<std::int64_t>((i % 500 + 1) * 1000), domain::Currency::VND),
            domain::Quantity(static_cast<std::int64_t>((i % 200) + 1)));
    }
    return products;
}

std::vector<domain::Sku> generateMixedQueries(std::size_t recordCount, std::size_t queryCount) {
    std::mt19937_64 rng(42ULL);
    std::uniform_int_distribution<std::size_t> hitDist(0, recordCount - 1);

    std::vector<domain::Sku> queries;
    queries.reserve(queryCount);
    for (std::size_t q = 0; q < queryCount; ++q) {
        if (q % 2 == 0) {
            const std::size_t idx = hitDist(rng);
            queries.emplace_back("SKU-" + std::to_string(1000000ULL + idx));
        } else {
            queries.emplace_back("MISS-" + std::to_string(q));
        }
    }
    return queries;
}

const domain::Product* linearFind(const std::vector<domain::Product>& items, const domain::Sku& key) {
    for (const domain::Product& p : items) {
        if (p.sku() == key) {
            return &p;
        }
    }
    return nullptr;
}

ScaleBenchmarkResult runScaleBenchmark(std::size_t recordCount, std::size_t queryCount) {
    using Clock = std::chrono::steady_clock;

    const std::vector<domain::Product> dataset = generateProducts(recordCount);
    const std::vector<domain::Sku> queries = generateMixedQueries(recordCount, queryCount);

    volatile std::uint64_t sink = 0;
    ScaleBenchmarkResult res;
    res.recordCount = recordCount;
    res.queryCount = queryCount;

    // 1. Bulk load into from-scratch HashTable<Sku, Product>
    dsa::HashTable<domain::Sku, domain::Product, dsa::adapters::SkuHasher> table;
    const auto loadStart = Clock::now();
    for (const domain::Product& p : dataset) {
        table.insert(p.sku(), p);
    }
    const auto loadEnd = Clock::now();
    res.hashBulkLoadMs =
        std::chrono::duration<double, std::milli>(loadEnd - loadStart).count();
    res.hashLoadFactor = table.loadFactor();
    res.hashCapacity = table.capacity();

    // 2. HashTable exact lookup benchmark
    std::uint64_t hashCheck = 0;
    const auto hashStart = Clock::now();
    for (const domain::Sku& q : queries) {
        const domain::Product* found = table.find(q);
        if (found != nullptr) {
            hashCheck += static_cast<std::uint64_t>(found->unitPrice().amount());
        }
    }
    const auto hashEnd = Clock::now();
    sink += hashCheck;
    res.hashLookupMs =
        std::chrono::duration<double, std::milli>(hashEnd - hashStart).count();

    // 3. Naive Linear Scan lookup benchmark
    std::uint64_t linearCheck = 0;
    const auto linearStart = Clock::now();
    for (const domain::Sku& q : queries) {
        const domain::Product* found = linearFind(dataset, q);
        if (found != nullptr) {
            linearCheck += static_cast<std::uint64_t>(found->unitPrice().amount());
        }
    }
    const auto linearEnd = Clock::now();
    sink += linearCheck;
    res.linearLookupMs =
        std::chrono::duration<double, std::milli>(linearEnd - linearStart).count();

    res.speedup = (res.hashLookupMs > 0.0) ? (res.linearLookupMs / res.hashLookupMs) : 0.0;
    res.checksum = static_cast<std::uint64_t>(sink);

    // 4. SR2 Batch deduplication benchmark (recordCount + 500 duplicate rows)
    std::vector<domain::ProductImportRow> batch;
    batch.reserve(recordCount + 500);
    for (std::size_t i = 0; i < recordCount; ++i) {
        batch.push_back(domain::ProductImportRow{
            "SKU-" + std::to_string(1000000ULL + i),
            "Catalog Item " + std::to_string(i),
            static_cast<std::int64_t>((i % 500 + 1) * 1000),
            domain::Currency::VND,
            static_cast<std::int64_t>((i % 200) + 1),
        });
    }
    for (std::size_t d = 0; d < 500; ++d) {
        batch.push_back(domain::ProductImportRow{
            "SKU-" + std::to_string(1000000ULL + (d % 50)),
            "Duplicate Row",
            1000,
            domain::Currency::VND,
            1,
        });
    }

    auto index = std::make_unique<dsa::adapters::ProductHashIndex>();
    domain::Inventory inv(std::move(index));
    dsa::adapters::HashSkuFrequencyCounter counter;

    const auto batchStart = Clock::now();
    const domain::BatchImportReport report = inv.importBatch(batch, counter);
    const auto batchEnd = Clock::now();
    res.sr2BatchDedupMs =
        std::chrono::duration<double, std::milli>(batchEnd - batchStart).count();
    res.checksum += static_cast<std::uint64_t>(report.acceptedCount + report.duplicateCount);

    return res;
}

std::string toJson(const std::vector<ScaleBenchmarkResult>& results) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(4);
    oss << "{\n";
    oss << "  \"benchmark\": \"MC1_HashTable_vs_LinearScan_and_SR2_BatchDedup\",\n";
    oss << "  \"seed\": 42,\n";
    oss << "  \"scales\": [\n";
    for (std::size_t i = 0; i < results.size(); ++i) {
        const auto& r = results[i];
        oss << "    {\n";
        oss << "      \"record_count\": " << r.recordCount << ",\n";
        oss << "      \"query_count\": " << r.queryCount << ",\n";
        oss << "      \"hash_bulk_load_ms\": " << r.hashBulkLoadMs << ",\n";
        oss << "      \"hash_lookup_ms\": " << r.hashLookupMs << ",\n";
        oss << "      \"linear_lookup_ms\": " << r.linearLookupMs << ",\n";
        oss << "      \"speedup_factor\": " << r.speedup << ",\n";
        oss << "      \"sr2_batch_dedup_ms\": " << r.sr2BatchDedupMs << ",\n";
        oss << "      \"hash_capacity\": " << r.hashCapacity << ",\n";
        oss << "      \"hash_load_factor\": " << r.hashLoadFactor << ",\n";
        oss << "      \"checksum\": " << r.checksum << "\n";
        oss << "    }" << (i + 1 < results.size() ? "," : "") << "\n";
    }
    oss << "  ]\n";
    oss << "}\n";
    return oss.str();
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string outPath;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--out") {
            outPath = argv[i + 1];
        }
    }

    const std::size_t queryCount = 5000;
    const std::vector<std::size_t> scales{10000, 50000, 100000};

    std::vector<ScaleBenchmarkResult> results;
    results.reserve(scales.size());
    for (std::size_t n : scales) {
        results.push_back(runScaleBenchmark(n, queryCount));
    }

    const std::string json = toJson(results);
    std::cout << json;

    if (!outPath.empty()) {
        std::ofstream out(outPath, std::ios::trunc);
        if (!out) {
            std::cerr << "Failed to open benchmark output file: " << outPath << '\n';
            return 1;
        }
        out << json;
    }
    return 0;
}
