#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "domain/ports/IOrderDispatchIndex.hpp"
#include "dsa/adapters/OrderDispatchHeapAdapter.hpp"

namespace {

using domain::ports::DispatchTicket;
using domain::ports::hasHigherDispatchPriority;

struct OpSpec {
    int type;  // 0 = updatePriority, 1 = remove, 2 = popTop
    std::string orderId;
    int newPriority;
};

struct ScaleResult {
    int recordCount = 0;
    double dsaMs = 0.0;
    double naiveMs = 0.0;
    double speedupFactor = 0.0;
    bool checksumMatch = false;
    std::uint64_t dsaChecksum = 0;
    std::uint64_t naiveChecksum = 0;
};

std::uint64_t mixTicketHash(const DispatchTicket& t) {
    std::uint64_t h = 14695981039346656037ULL;
    for (unsigned char c : t.orderId) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    h ^= static_cast<std::uint64_t>(t.priorityScore) * 0x9e3779b97f4a7c15ULL;
    h ^= static_cast<std::uint64_t>(t.createdAtEpoch);
    return h;
}

class NaiveDispatchVector {
public:
    explicit NaiveDispatchVector(std::size_t reserveCap) {
        tickets_.reserve(reserveCap);
    }

    void enqueue(const DispatchTicket& ticket) {
        tickets_.push_back(ticket);
    }

    void updatePriority(const std::string& orderId, int newPriority) {
        for (auto& t : tickets_) {
            if (t.orderId == orderId) {
                t.priorityScore = newPriority;
                return;
            }
        }
    }

    void remove(const std::string& orderId) {
        for (std::size_t i = 0; i < tickets_.size(); ++i) {
            if (tickets_[i].orderId == orderId) {
                tickets_[i] = std::move(tickets_.back());
                tickets_.pop_back();
                return;
            }
        }
    }

    DispatchTicket popTop() {
        std::size_t bestIdx = 0;
        for (std::size_t i = 1; i < tickets_.size(); ++i) {
            if (hasHigherDispatchPriority(tickets_[i], tickets_[bestIdx])) {
                bestIdx = i;
            }
        }
        DispatchTicket top = std::move(tickets_[bestIdx]);
        tickets_[bestIdx] = std::move(tickets_.back());
        tickets_.pop_back();
        return top;
    }

    const DispatchTicket& peekTop() const {
        std::size_t bestIdx = 0;
        for (std::size_t i = 1; i < tickets_.size(); ++i) {
            if (hasHigherDispatchPriority(tickets_[i], tickets_[bestIdx])) {
                bestIdx = i;
            }
        }
        return tickets_[bestIdx];
    }

    std::size_t size() const { return tickets_.size(); }

private:
    std::vector<DispatchTicket> tickets_;
};

ScaleResult runScale(int n) {
    constexpr std::uint32_t kSeed = 42;
    constexpr int kUpdateOps = 1000;
    constexpr int kRemoveOps = 500;
    constexpr int kPopOps = 500;

    std::mt19937 rng(kSeed + static_cast<std::uint32_t>(n));
    std::uniform_int_distribution<int> prioDist(1, 100);

    std::vector<DispatchTicket> initial;
    initial.reserve(static_cast<std::size_t>(n));
    std::vector<bool> alive(static_cast<std::size_t>(n), true);

    for (int i = 0; i < n; ++i) {
        initial.emplace_back("ORD-" + std::to_string(i), prioDist(rng), 1700000000LL + i);
    }

    std::vector<OpSpec> ops;
    ops.reserve(kUpdateOps + kRemoveOps + kPopOps);
    std::uniform_int_distribution<int> idxDist(0, n - 1);

    for (int u = 0; u < kUpdateOps; ++u) {
        int idx = idxDist(rng);
        while (!alive[static_cast<std::size_t>(idx)]) {
            idx = (idx + 1) % n;
        }
        ops.push_back(OpSpec{0, initial[static_cast<std::size_t>(idx)].orderId, prioDist(rng) + 50});
    }
    for (int r = 0; r < kRemoveOps; ++r) {
        int idx = idxDist(rng);
        while (!alive[static_cast<std::size_t>(idx)]) {
            idx = (idx + 1) % n;
        }
        alive[static_cast<std::size_t>(idx)] = false;
        ops.push_back(OpSpec{1, initial[static_cast<std::size_t>(idx)].orderId, 0});
    }
    for (int p = 0; p < kPopOps; ++p) {
        ops.push_back(OpSpec{2, "", 0});
    }

    // 1. IndexedHeap run
    dsa::adapters::OrderDispatchHeapAdapter indexed(static_cast<std::size_t>(n));
    for (const auto& t : initial) {
        indexed.enqueue(t);
    }

    std::uint64_t dsaChecksum = 0;
    const auto dsaStart = std::chrono::steady_clock::now();
    for (const auto& op : ops) {
        if (op.type == 0) {
            indexed.updatePriority(op.orderId, op.newPriority);
        } else if (op.type == 1) {
            indexed.remove(op.orderId);
        } else {
            dsaChecksum ^= mixTicketHash(indexed.popTop());
        }
    }
    const auto dsaEnd = std::chrono::steady_clock::now();
    dsaChecksum ^= mixTicketHash(indexed.peekTop());
    dsaChecksum += static_cast<std::uint64_t>(indexed.size());

    // 2. Naive vector scan run
    NaiveDispatchVector naive(static_cast<std::size_t>(n));
    for (const auto& t : initial) {
        naive.enqueue(t);
    }

    std::uint64_t naiveChecksum = 0;
    const auto naiveStart = std::chrono::steady_clock::now();
    for (const auto& op : ops) {
        if (op.type == 0) {
            naive.updatePriority(op.orderId, op.newPriority);
        } else if (op.type == 1) {
            naive.remove(op.orderId);
        } else {
            naiveChecksum ^= mixTicketHash(naive.popTop());
        }
    }
    const auto naiveEnd = std::chrono::steady_clock::now();
    naiveChecksum ^= mixTicketHash(naive.peekTop());
    naiveChecksum += static_cast<std::uint64_t>(naive.size());

    const double dsaMs =
        std::chrono::duration<double, std::milli>(dsaEnd - dsaStart).count();
    const double naiveMs =
        std::chrono::duration<double, std::milli>(naiveEnd - naiveStart).count();

    ScaleResult res;
    res.recordCount = n;
    res.dsaMs = dsaMs;
    res.naiveMs = naiveMs;
    res.speedupFactor = (dsaMs > 0.0) ? (naiveMs / dsaMs) : 0.0;
    res.checksumMatch = (dsaChecksum == naiveChecksum);
    res.dsaChecksum = dsaChecksum;
    res.naiveChecksum = naiveChecksum;
    return res;
}

std::string buildJson(const std::vector<ScaleResult>& results) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(4);
    out << "{\n"
        << "  \"benchmark\": \"MC2a_IndexedHeap_vs_NaiveLinearScan\",\n"
        << "  \"owner\": \"Hao\",\n"
        << "  \"seed\": 42,\n"
        << "  \"workload\": \"1000 updatePriority + 500 removeByOrderId + 500 popTop\",\n"
        << "  \"scales\": [\n";
    for (std::size_t i = 0; i < results.size(); ++i) {
        const auto& r = results[i];
        out << "    {\n"
            << "      \"record_count\": " << r.recordCount << ",\n"
            << "      \"dsa_ms\": " << r.dsaMs << ",\n"
            << "      \"naive_ms\": " << r.naiveMs << ",\n"
            << "      \"speedup_factor\": " << r.speedupFactor << ",\n"
            << "      \"checksum_match\": " << (r.checksumMatch ? "true" : "false") << ",\n"
            << "      \"dsa_checksum\": " << r.dsaChecksum << ",\n"
            << "      \"naive_checksum\": " << r.naiveChecksum << "\n"
            << "    }" << (i + 1 < results.size() ? "," : "") << "\n";
    }
    out << "  ]\n"
        << "}\n";
    return out.str();
}

}  // namespace

int main() {
    const std::vector<int> scales = {10000, 50000, 100000};
    std::vector<ScaleResult> results;
    results.reserve(scales.size());

    for (int n : scales) {
        const ScaleResult r = runScale(n);
        if (!r.checksumMatch) {
            std::cerr << "[ERROR] Checksum mismatch at N=" << n << '\n';
            return 1;
        }
        results.push_back(r);
    }

    const std::string json = buildJson(results);
    std::cout << json;

    std::error_code ec;
    std::filesystem::create_directories("artifacts/benchmarks", ec);
    std::ofstream file("artifacts/benchmarks/mc2a_indexed_heap_results.json");
    if (file.is_open()) {
        file << json;
    }
    return 0;
}
