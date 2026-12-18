#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "benchmarks/DataGenerator.hpp"
#include "dsa/CircularBuffer.hpp"

namespace {

struct CircularScaleBenchmark {
    std::size_t eventCount = 0;
    std::size_t windowK = 0;
    double ringPushMs = 0.0;
    double vectorShiftMs = 0.0;
    double speedup = 0.0;
    std::uint64_t ringChecksum = 0;
    std::uint64_t vectorChecksum = 0;
};

std::uint64_t computeSnapshotChecksum(const std::vector<benchmarks::StockMovementEvent>& snap) {
    std::uint64_t h = snap.size();
    for (const auto& ev : snap) {
        h = h * 131ULL + static_cast<std::uint64_t>(ev.eventId);
        h = h * 131ULL + static_cast<std::uint64_t>(ev.deltaQty + 1000);
    }
    return h;
}

CircularScaleBenchmark runScale(const benchmarks::DataGenerator& gen,
                                std::size_t eventCount,
                                std::size_t windowK) {
    using Clock = std::chrono::steady_clock;

    const std::vector<benchmarks::StockMovementEvent> events =
        gen.generateStockMovements(eventCount, 10000);

    CircularScaleBenchmark res;
    res.eventCount = eventCount;
    res.windowK = windowK;

    // 1. Custom dsa::CircularBuffer<T> — O(1) pushOverwrite
    constexpr int kTrials = 5;
    std::vector<double> ringTimes;
    ringTimes.reserve(kTrials);
    std::uint64_t ringCheck = 0;

    for (int trial = 0; trial < kTrials; ++trial) {
        dsa::CircularBuffer<benchmarks::StockMovementEvent> ring(windowK);
        const auto start = Clock::now();
        for (const auto& ev : events) {
            ring.pushOverwrite(ev);
        }
        const auto end = Clock::now();
        ringTimes.push_back(std::chrono::duration<double, std::milli>(end - start).count());
        ringCheck = computeSnapshotChecksum(ring.snapshotOldestToNewest());
    }
    std::sort(ringTimes.begin(), ringTimes.end());
    res.ringPushMs = ringTimes[kTrials / 2];  // median
    res.ringChecksum = ringCheck;

    // 2. Naive Baseline: std::vector shift-left (erase(begin()) when full -> O(K) per push)
    std::vector<double> vecTimes;
    vecTimes.reserve(kTrials);
    std::uint64_t vecCheck = 0;

    for (int trial = 0; trial < kTrials; ++trial) {
        std::vector<benchmarks::StockMovementEvent> naiveWindow;
        naiveWindow.reserve(windowK);
        const auto start = Clock::now();
        for (const auto& ev : events) {
            if (naiveWindow.size() == windowK) {
                naiveWindow.erase(naiveWindow.begin());
            }
            naiveWindow.push_back(ev);
        }
        const auto end = Clock::now();
        vecTimes.push_back(std::chrono::duration<double, std::milli>(end - start).count());
        vecCheck = computeSnapshotChecksum(naiveWindow);
    }
    std::sort(vecTimes.begin(), vecTimes.end());
    res.vectorShiftMs = vecTimes[kTrials / 2];  // median
    res.vectorChecksum = vecCheck;

    res.speedup = res.ringPushMs > 0.0 ? (res.vectorShiftMs / res.ringPushMs) : 0.0;
    return res;
}

std::string buildJson(const std::vector<CircularScaleBenchmark>& results) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(4);
    out << "{\n";
    out << "  \"benchmark\": \"SR5_CircularBuffer_vs_VectorShift\",\n";
    out << "  \"seed\": 42,\n";
    out << "  \"scales\": [\n";
    for (std::size_t i = 0; i < results.size(); ++i) {
        const auto& r = results[i];
        out << "    {\n";
        out << "      \"record_count\": " << r.eventCount << ",\n";
        out << "      \"window_k\": " << r.windowK << ",\n";
        out << "      \"circular_buffer_ms\": " << r.ringPushMs << ",\n";
        out << "      \"vector_shift_ms\": " << r.vectorShiftMs << ",\n";
        out << "      \"speedup_factor\": " << r.speedup << ",\n";
        out << "      \"circular_checksum\": " << r.ringChecksum << ",\n";
        out << "      \"vector_checksum\": " << r.vectorChecksum << "\n";
        out << "    }" << (i + 1 < results.size() ? "," : "") << "\n";
    }
    out << "  ]\n";
    out << "}\n";
    return out.str();
}

}  // namespace

int main(int argc, char** argv) {
    const std::string outputPath =
        argc > 1 ? std::string(argv[1]) : std::string("artifacts/benchmarks/sr5_circular_buffer_results.json");
    const std::vector<std::size_t> scales = {10000ULL, 50000ULL, 100000ULL};
    constexpr std::size_t kWindowSize = 500;

    benchmarks::DataGenerator gen(42ULL);
    std::vector<CircularScaleBenchmark> results;
    results.reserve(scales.size());

    std::cout << "=== BENCHMARK SR5: dsa::CircularBuffer<T> vs Naive Vector Shift (seed=42, K="
              << kWindowSize << ") ===\n";

    for (const std::size_t n : scales) {
        const CircularScaleBenchmark r = runScale(gen, n, kWindowSize);
        if (r.ringChecksum != r.vectorChecksum) {
            std::cerr << "[ERROR] Checksum mismatch at scale N=" << n << "\n";
            return 1;
        }
        results.push_back(r);
        std::cout << std::fixed << std::setprecision(4)
                  << "N=" << r.eventCount
                  << " | ring=" << r.ringPushMs << " ms"
                  << " | vector_shift=" << r.vectorShiftMs << " ms"
                  << " | speedup=" << std::setprecision(2) << r.speedup << "x"
                  << " | checksum=" << r.ringChecksum << " (MATCH)\n";
    }

    std::ofstream jsonOut(outputPath);
    if (!jsonOut) {
        std::cerr << "[ERROR] Cannot write JSON report to " << outputPath << "\n";
        return 1;
    }
    jsonOut << buildJson(results);
    jsonOut.close();
    std::cout << "Saved JSON report to: " << outputPath << "\n";
    return 0;
}
