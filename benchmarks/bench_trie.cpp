#include <algorithm>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "dsa/Trie.hpp"

namespace {

struct TrieScaleBenchmark {
    std::size_t recordCount = 0;
    std::size_t queryCount = 0;
    int topK = 10;
    double trieBuildMs = 0.0;
    double trieQueryMs = 0.0;
    double linearQueryMs = 0.0;
    double speedup = 0.0;
    int trieNodes = 0;
    unsigned long long trieChecksum = 0;
    unsigned long long linearChecksum = 0;
};

std::vector<std::string> generateCatalogSkus(std::size_t count) {
    static const char* kCategories[] = {"LAP", "MOU", "KEY", "MON", "CAM", "SSD", "RAM", "HUB", "MIC", "SPK"};
    std::vector<std::string> skus;
    skus.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const char* cat = kCategories[i % 10];
        const std::size_t serial = 100000ULL + i;
        skus.push_back(std::string(cat) + "-" + std::to_string(serial));
    }
    return skus;
}

std::vector<std::string> generatePrefixQueries(std::size_t recordCount, std::size_t queryCount) {
    static const char* kCategories[] = {"LAP", "MOU", "KEY", "MON", "CAM", "SSD", "RAM", "HUB", "MIC", "SPK"};
    std::mt19937_64 rng(42ULL);
    std::uniform_int_distribution<std::size_t> idxDist(0, recordCount - 1);

    std::vector<std::string> queries;
    queries.reserve(queryCount);
    for (std::size_t q = 0; q < queryCount; ++q) {
        if (q % 5 == 0) {
            queries.push_back("ZZZ-" + std::to_string(q));  // khong khop
        } else {
            const std::size_t idx = idxDist(rng);
            const char* cat = kCategories[idx % 10];
            const std::string num = std::to_string(100000ULL + idx);
            queries.push_back(std::string(cat) + "-" + num.substr(0, 3));
        }
    }
    return queries;
}

std::vector<std::string> linearSuggestTopK(const std::vector<std::string>& items, const std::string& prefix, int k) {
    std::vector<std::string> matches;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const std::string& item = items[i];
        if (item.size() >= prefix.size() && item.compare(0, prefix.size(), prefix) == 0) {
            matches.push_back(item);
        }
    }
    const std::size_t limit = static_cast<std::size_t>(k) < matches.size() ? static_cast<std::size_t>(k) : matches.size();
    std::partial_sort(matches.begin(), matches.begin() + static_cast<std::ptrdiff_t>(limit), matches.end());
    matches.resize(limit);
    return matches;
}

unsigned long long hashSuggestions(const std::vector<std::string>& list) {
    unsigned long long h = list.size();
    for (std::size_t i = 0; i < list.size(); ++i) {
        for (std::size_t j = 0; j < list[i].size(); ++j) {
            h = h * 131ULL + static_cast<unsigned char>(list[i][j]);
        }
    }
    return h;
}

TrieScaleBenchmark runScaleBenchmark(std::size_t recordCount, std::size_t queryCount, int topK) {
    using Clock = std::chrono::steady_clock;

    const std::vector<std::string> dataset = generateCatalogSkus(recordCount);
    const std::vector<std::string> queries = generatePrefixQueries(recordCount, queryCount);

    TrieScaleBenchmark res;
    res.recordCount = recordCount;
    res.queryCount = queryCount;
    res.topK = topK;

    dsa::Trie trie;
    const Clock::time_point tBuildStart = Clock::now();
    for (std::size_t i = 0; i < dataset.size(); ++i) {
        trie.insert(dataset[i]);
    }
    const Clock::time_point tBuildEnd = Clock::now();
    res.trieBuildMs = std::chrono::duration<double, std::milli>(tBuildEnd - tBuildStart).count();
    res.trieNodes = trie.nodeCount();

    volatile unsigned long long trieSink = 0;
    const Clock::time_point tTrieStart = Clock::now();
    for (std::size_t q = 0; q < queries.size(); ++q) {
        const std::vector<std::string> found = trie.suggestTopK(queries[q], topK);
        trieSink += hashSuggestions(found);
    }
    const Clock::time_point tTrieEnd = Clock::now();
    res.trieQueryMs = std::chrono::duration<double, std::milli>(tTrieEnd - tTrieStart).count();
    res.trieChecksum = trieSink;

    volatile unsigned long long linearSink = 0;
    const Clock::time_point tLinearStart = Clock::now();
    for (std::size_t q = 0; q < queries.size(); ++q) {
        const std::vector<std::string> found = linearSuggestTopK(dataset, queries[q], topK);
        linearSink += hashSuggestions(found);
    }
    const Clock::time_point tLinearEnd = Clock::now();
    res.linearQueryMs = std::chrono::duration<double, std::milli>(tLinearEnd - tLinearStart).count();
    res.linearChecksum = linearSink;

    res.speedup = res.trieQueryMs > 0.0 ? (res.linearQueryMs / res.trieQueryMs) : 0.0;
    return res;
}

std::string buildJsonReport(const std::vector<TrieScaleBenchmark>& results) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(4);
    out << "{\n";
    out << "  \"benchmark\": \"SR4_Trie_vs_LinearPrefixScan\",\n";
    out << "  \"seed\": 42,\n";
    out << "  \"scales\": [\n";
    for (std::size_t i = 0; i < results.size(); ++i) {
        const TrieScaleBenchmark& r = results[i];
        out << "    {\n";
        out << "      \"record_count\": " << r.recordCount << ",\n";
        out << "      \"query_count\": " << r.queryCount << ",\n";
        out << "      \"top_k\": " << r.topK << ",\n";
        out << "      \"trie_build_ms\": " << r.trieBuildMs << ",\n";
        out << "      \"trie_query_ms\": " << r.trieQueryMs << ",\n";
        out << "      \"linear_query_ms\": " << r.linearQueryMs << ",\n";
        out << "      \"speedup_factor\": " << r.speedup << ",\n";
        out << "      \"trie_nodes\": " << r.trieNodes << ",\n";
        out << "      \"trie_checksum\": " << r.trieChecksum << ",\n";
        out << "      \"linear_checksum\": " << r.linearChecksum << "\n";
        out << "    }" << (i + 1 < results.size() ? "," : "") << "\n";
    }
    out << "  ]\n";
    out << "}\n";
    return out.str();
}

}  // namespace

int main(int argc, char** argv) {
    const std::string outputPath = argc > 1 ? std::string(argv[1]) : std::string("sr4_trie_results.json");
    const std::vector<std::size_t> scales = {10000ULL, 50000ULL, 100000ULL};
    const std::size_t queryCount = 1000ULL;
    const int topK = 10;

    std::vector<TrieScaleBenchmark> results;
    results.reserve(scales.size());

    std::cout << "=== BENCHMARK SR4: dsa::Trie vs Linear Prefix Scan (seed=42, queries=" << queryCount << ", K=" << topK << ") ===\n";
    for (std::size_t i = 0; i < scales.size(); ++i) {
        const TrieScaleBenchmark r = runScaleBenchmark(scales[i], queryCount, topK);
        if (r.trieChecksum != r.linearChecksum) {
            std::cerr << "[ERROR] Checksum mismatch at scale " << r.recordCount << "\n";
            return 1;
        }
        results.push_back(r);
        std::cout << std::fixed << std::setprecision(4)
                  << "N=" << r.recordCount
                  << " | build=" << r.trieBuildMs << " ms"
                  << " | trie=" << r.trieQueryMs << " ms"
                  << " | linear=" << r.linearQueryMs << " ms"
                  << " | speedup=" << std::setprecision(2) << r.speedup << "x"
                  << " | nodes=" << r.trieNodes
                  << " | checksum=" << r.trieChecksum << " (MATCH)\n";
    }

    std::ofstream jsonOut(outputPath);
    if (!jsonOut) {
        std::cerr << "[ERROR] Cannot write JSON report to " << outputPath << "\n";
        return 1;
    }
    jsonOut << buildJsonReport(results);
    jsonOut.close();
    std::cout << "Saved JSON report to: " << outputPath << "\n";
    return 0;
}
