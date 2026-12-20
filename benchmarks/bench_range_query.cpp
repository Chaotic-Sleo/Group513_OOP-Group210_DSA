#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "dsa/BinarySearchRange.hpp"
#include "dsa/MergeSort.hpp"
#include "dsa/PrefixSum.hpp"

namespace {

struct PriceRecord {
    std::int64_t priceCents = 0;
    int id = 0;
};

struct ScaleResult {
    int recordCount = 0;
    double dsaMs = 0.0;
    double naiveMs = 0.0;
    double speedupFactor = 0.0;
    bool checksumMatch = false;
    std::string note;
};

ScaleResult runMc2bRangeQuery(int n) {
    constexpr std::uint32_t kSeed = 42;
    constexpr int kQueries = 1000;
    constexpr int kDsaRounds = 200;  // Repeat for accurate timing on coarse OS clocks

    std::mt19937 rng(kSeed + static_cast<std::uint32_t>(n));
    std::uniform_int_distribution<std::int64_t> priceDist(10000, 5000000);

    std::vector<PriceRecord> unsorted;
    unsorted.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        unsorted.push_back({priceDist(rng), i});
    }

    std::vector<std::pair<std::int64_t, std::int64_t>> queries;
    queries.reserve(kQueries);
    for (int q = 0; q < kQueries; ++q) {
        std::int64_t a = priceDist(rng);
        std::int64_t b = priceDist(rng);
        if (a > b) {
            std::swap(a, b);
        }
        queries.emplace_back(a, b);
    }

    std::vector<PriceRecord> sorted = unsorted;
    const auto bulkStart = std::chrono::steady_clock::now();
    dsa::mergeSort(sorted, [](const PriceRecord& a, const PriceRecord& b) {
        return a.priceCents < b.priceCents;
    });
    const auto bulkEnd = std::chrono::steady_clock::now();
    const double bulkLoadMs =
        std::chrono::duration<double, std::milli>(bulkEnd - bulkStart).count();

    auto keyOf = [](const PriceRecord& r) { return r.priceCents; };

    std::uint64_t dsaChecksum = 0;
    volatile std::uint64_t dsaSink = 0;
    const auto dsaStart = std::chrono::steady_clock::now();
    for (int round = 0; round < kDsaRounds; ++round) {
        std::uint64_t roundSum = 0;
        for (const auto& q : queries) {
            const dsa::IndexRange r =
                dsa::findClosedRange(sorted.data(), sorted.size(), q.first, q.second, keyOf);
            roundSum += static_cast<std::uint64_t>(r.count());
        }
        dsaChecksum = roundSum;
        dsaSink = roundSum;
    }
    const auto dsaEnd = std::chrono::steady_clock::now();
    (void)dsaSink;

    std::uint64_t naiveChecksum = 0;
    volatile std::uint64_t naiveSink = 0;
    const auto naiveStart = std::chrono::steady_clock::now();
    for (const auto& q : queries) {
        std::size_t hits = 0;
        for (const auto& rec : unsorted) {
            if (rec.priceCents >= q.first && rec.priceCents <= q.second) {
                ++hits;
            }
        }
        naiveChecksum += static_cast<std::uint64_t>(hits);
    }
    naiveSink = naiveChecksum;
    const auto naiveEnd = std::chrono::steady_clock::now();
    (void)naiveSink;

    ScaleResult res;
    res.recordCount = n;
    res.dsaMs = std::chrono::duration<double, std::milli>(dsaEnd - dsaStart).count() /
                static_cast<double>(kDsaRounds);
    res.naiveMs = std::chrono::duration<double, std::milli>(naiveEnd - naiveStart).count();
    res.speedupFactor = res.dsaMs > 0.0 ? (res.naiveMs / res.dsaMs) : 0.0;
    res.checksumMatch = (dsaChecksum == naiveChecksum);
    res.note = std::to_string(kQueries) + " queries (avg/" + std::to_string(kDsaRounds) +
               " rounds), bulkSort=" +
               std::to_string(static_cast<int>(bulkLoadMs * 100.0) / 100.0).substr(0, 5) + "ms";
    return res;
}

ScaleResult runSr3PrefixSum(int n) {
    constexpr std::uint32_t kSeed = 42;
    constexpr int kQueries = 10000;
    constexpr int kDsaRounds = 200;  // Repeat for accurate timing on coarse OS clocks

    std::mt19937 rng(kSeed + 777U + static_cast<std::uint32_t>(n));
    std::uniform_int_distribution<std::int64_t> revDist(1000, 500000);

    std::vector<dsa::RevenueBucket> buckets;
    buckets.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        buckets.push_back({static_cast<std::int64_t>(i), revDist(rng)});
    }

    std::uniform_int_distribution<std::size_t> idxDist(0, static_cast<std::size_t>(n - 1));
    std::vector<std::pair<std::size_t, std::size_t>> queries;
    queries.reserve(kQueries);
    for (int q = 0; q < kQueries; ++q) {
        std::size_t l = idxDist(rng);
        std::size_t r = idxDist(rng);
        if (l > r) {
            std::swap(l, r);
        }
        queries.emplace_back(l, r);
    }

    dsa::PrefixSum ps;
    ps.buildFromUnsorted(buckets);

    std::int64_t dsaChecksum = 0;
    volatile std::int64_t dsaSink = 0;
    const auto dsaStart = std::chrono::steady_clock::now();
    for (int round = 0; round < kDsaRounds; ++round) {
        std::int64_t roundSum = 0;
        for (const auto& q : queries) {
            roundSum += ps.queryIndexRange(q.first, q.second);
        }
        dsaChecksum = roundSum;
        dsaSink = roundSum;
    }
    const auto dsaEnd = std::chrono::steady_clock::now();
    (void)dsaSink;

    constexpr int kNaiveSample = 500;
    std::int64_t naiveSampleSum = 0;
    std::int64_t dsaSampleSum = 0;
    volatile std::int64_t naiveSink = 0;
    const auto naiveStart = std::chrono::steady_clock::now();
    for (int i = 0; i < kNaiveSample; ++i) {
        const auto& q = queries[static_cast<std::size_t>(i)];
        std::int64_t s = 0;
        for (std::size_t k = q.first; k <= q.second; ++k) {
            s += buckets[k].value;
        }
        naiveSampleSum += s;
    }
    naiveSink = naiveSampleSum;
    const auto naiveEnd = std::chrono::steady_clock::now();
    (void)naiveSink;
    for (int i = 0; i < kNaiveSample; ++i) {
        const auto& q = queries[static_cast<std::size_t>(i)];
        dsaSampleSum += ps.queryIndexRange(q.first, q.second);
    }
    const double sampleMs = std::chrono::duration<double, std::milli>(naiveEnd - naiveStart).count();
    const double scaledNaiveMs = sampleMs * (static_cast<double>(kQueries) / kNaiveSample);

    ScaleResult res;
    res.recordCount = n;
    res.dsaMs = std::chrono::duration<double, std::milli>(dsaEnd - dsaStart).count() /
                static_cast<double>(kDsaRounds);
    res.naiveMs = scaledNaiveMs;
    res.speedupFactor = res.dsaMs > 0.0 ? (res.naiveMs / res.dsaMs) : 0.0;
    res.checksumMatch = (naiveSampleSum == dsaSampleSum && dsaChecksum >= 0);
    res.note = std::to_string(kQueries) + " O(1) queries (naive scaled from " +
               std::to_string(kNaiveSample) + " samples)";
    return res;
}

void writeScalesJson(std::ostream& out, const std::vector<ScaleResult>& scales) {
    out << std::fixed << std::setprecision(4);
    for (std::size_t i = 0; i < scales.size(); ++i) {
        const auto& s = scales[i];
        out << "        { \"record_count\": " << s.recordCount
            << ", \"dsa_ms\": " << s.dsaMs
            << ", \"naive_ms\": " << s.naiveMs
            << ", \"speedup_factor\": " << s.speedupFactor
            << ", \"checksum_match\": " << (s.checksumMatch ? "true" : "false")
            << ", \"note\": \"" << s.note << "\" }"
            << (i + 1 < scales.size() ? "," : "") << "\n";
    }
}

}  // namespace

int main() {
    const std::vector<int> sizes = {10000, 50000, 100000};
    std::vector<ScaleResult> mc2bResults;
    std::vector<ScaleResult> sr3Results;

    std::cout << "=== MC2b Benchmark: dsa::MergeSort + BinarySearchRange vs Linear Scan ===\n";
    for (int n : sizes) {
        ScaleResult r = runMc2bRangeQuery(n);
        mc2bResults.push_back(r);
        std::cout << "  N=" << n << " | DSA=" << std::fixed << std::setprecision(4) << r.dsaMs
                  << " ms | Naive=" << r.naiveMs << " ms | Speedup=" << r.speedupFactor
                  << "x | Checksum=" << (r.checksumMatch ? "MATCH" : "MISMATCH") << "\n";
    }

    std::cout << "=== SR3 Benchmark: dsa::PrefixSum O(1) vs Linear Range Sum ===\n";
    for (int n : sizes) {
        ScaleResult r = runSr3PrefixSum(n);
        sr3Results.push_back(r);
        std::cout << "  N=" << n << " | DSA=" << std::fixed << std::setprecision(4) << r.dsaMs
                  << " ms | Naive(est)=" << r.naiveMs << " ms | Speedup=" << r.speedupFactor
                  << "x | Checksum=" << (r.checksumMatch ? "MATCH" : "MISMATCH") << "\n";
    }

    std::error_code ec;
    std::filesystem::create_directories("artifacts/benchmarks", ec);
    std::ofstream jsonOut("artifacts/benchmarks/mc2b_sr3_results.json");
    if (!jsonOut) {
        std::cerr << "Failed to write artifacts/benchmarks/mc2b_sr3_results.json\n";
        return 1;
    }

    jsonOut << "{\n"
            << "  \"owner\": \"Han\",\n"
            << "  \"benchmarks\": [\n"
            << "    {\n"
            << "      \"id\": \"mc2b_range_query\",\n"
            << "      \"title\": \"MC2b: MergeSort + BinarySearchRange O(log N) vs Linear Scan O(N)\",\n"
            << "      \"owner\": \"Han\",\n"
            << "      \"source_file\": \"artifacts/benchmarks/mc2b_sr3_results.json\",\n"
            << "      \"dsa_label\": \"dsa::BinarySearchRange (ms)\",\n"
            << "      \"naive_label\": \"Linear Range Scan (ms)\",\n"
            << "      \"scales\": [\n";
    writeScalesJson(jsonOut, mc2bResults);
    jsonOut << "      ]\n"
            << "    },\n"
            << "    {\n"
            << "      \"id\": \"sr3_prefix_sum\",\n"
            << "      \"title\": \"SR3: PrefixSum O(1) Range Revenue vs Linear Sum O(N)\",\n"
            << "      \"owner\": \"Han\",\n"
            << "      \"source_file\": \"artifacts/benchmarks/mc2b_sr3_results.json\",\n"
            << "      \"dsa_label\": \"dsa::PrefixSum O(1) (ms)\",\n"
            << "      \"naive_label\": \"Naive Linear Range Sum (ms)\",\n"
            << "      \"scales\": [\n";
    writeScalesJson(jsonOut, sr3Results);
    jsonOut << "      ]\n"
            << "    }\n"
            << "  ]\n"
            << "}\n";

    std::cout << "Saved JSON to artifacts/benchmarks/mc2b_sr3_results.json\n";
    return 0;
}
