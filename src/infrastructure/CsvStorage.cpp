#include "infrastructure/CsvStorage.hpp"

#include <atomic>
#include <cassert>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace infrastructure {

namespace {

std::atomic<int> gActiveCsvHandles{0};

// Dedicated RAII wrapper around std::ifstream guaranteeing deterministic close even on throw.
class ScopedInputFile {
public:
    explicit ScopedInputFile(const std::string& path) : stream_(path) {
        if (!stream_.is_open()) {
            throw std::runtime_error("CsvStorage: failed to open input file: " + path);
        }
        gActiveCsvHandles.fetch_add(1, std::memory_order_relaxed);
    }

    ~ScopedInputFile() noexcept {
        if (stream_.is_open()) {
            stream_.close();
        }
        gActiveCsvHandles.fetch_sub(1, std::memory_order_relaxed);
    }

    ScopedInputFile(const ScopedInputFile&) = delete;
    ScopedInputFile& operator=(const ScopedInputFile&) = delete;
    ScopedInputFile(ScopedInputFile&&) = delete;
    ScopedInputFile& operator=(ScopedInputFile&&) = delete;

    std::ifstream& stream() { return stream_; }

private:
    std::ifstream stream_;
};

// Dedicated RAII wrapper around std::ofstream guaranteeing flush + close even on throw.
class ScopedOutputFile {
public:
    explicit ScopedOutputFile(const std::string& path) : stream_(path, std::ios::trunc) {
        if (!stream_.is_open()) {
            throw std::runtime_error("CsvStorage: failed to open output file: " + path);
        }
        gActiveCsvHandles.fetch_add(1, std::memory_order_relaxed);
    }

    ~ScopedOutputFile() noexcept {
        if (stream_.is_open()) {
            stream_.flush();
            stream_.close();
        }
        gActiveCsvHandles.fetch_sub(1, std::memory_order_relaxed);
    }

    ScopedOutputFile(const ScopedOutputFile&) = delete;
    ScopedOutputFile& operator=(const ScopedOutputFile&) = delete;
    ScopedOutputFile(ScopedOutputFile&&) = delete;
    ScopedOutputFile& operator=(ScopedOutputFile&&) = delete;

    std::ofstream& stream() { return stream_; }

private:
    std::ofstream stream_;
};

std::string stripCarriageReturn(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

}  // namespace

CsvStorage::CsvStorage(std::string productsPath, std::string ordersPath, std::string policiesPath)
    : productsPath_(std::move(productsPath)),
      ordersPath_(std::move(ordersPath)),
      policiesPath_(std::move(policiesPath)) {
    if (productsPath_.empty() || ordersPath_.empty() || policiesPath_.empty()) {
        throw std::invalid_argument("CsvStorage file paths cannot be empty");
    }
    assert(keepsPromise());
}

bool CsvStorage::keepsPromise() const {
    return !productsPath_.empty() && !ordersPath_.empty() && !policiesPath_.empty();
}

int CsvStorage::activeOpenHandles() {
    return gActiveCsvHandles.load(std::memory_order_relaxed);
}

std::string CsvStorage::escapeCsvField(const std::string& field) {
    bool needsQuotes = false;
    for (const char ch : field) {
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) {
        return field;
    }
    std::string escaped;
    escaped.reserve(field.size() + 4);
    escaped.push_back('"');
    for (const char ch : field) {
        if (ch == '"') {
            escaped.push_back('"');
        }
        escaped.push_back(ch);
    }
    escaped.push_back('"');
    return escaped;
}

std::vector<std::string> CsvStorage::parseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(ch);
            }
        } else {
            if (ch == '"') {
                inQuotes = true;
            } else if (ch == ',') {
                fields.push_back(current);
                current.clear();
            } else {
                current.push_back(ch);
            }
        }
    }

    if (inQuotes) {
        throw std::runtime_error("CsvStorage: unterminated quoted CSV field");
    }
    fields.push_back(current);
    return fields;
}

std::int64_t CsvStorage::parseInt64OrThrow(const std::string& text,
                                           const std::string& context,
                                           std::size_t lineNumber) {
    if (text.empty()) {
        throw std::runtime_error("CsvStorage: empty integer field '" + context + "' at line " +
                                 std::to_string(lineNumber));
    }
    std::size_t processed = 0;
    long long parsed = 0;
    try {
        parsed = std::stoll(text, &processed);
    } catch (const std::exception&) {
        throw std::runtime_error("CsvStorage: malformed integer '" + text + "' for " + context +
                                 " at line " + std::to_string(lineNumber));
    }
    if (processed != text.size()) {
        throw std::runtime_error("CsvStorage: trailing characters in '" + text + "' for " +
                                 context + " at line " + std::to_string(lineNumber));
    }
    return static_cast<std::int64_t>(parsed);
}

int CsvStorage::parseIntOrThrow(const std::string& text,
                                const std::string& context,
                                std::size_t lineNumber) {
    const std::int64_t value = parseInt64OrThrow(text, context, lineNumber);
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) {
        throw std::runtime_error("CsvStorage: integer overflow for " + context + " at line " +
                                 std::to_string(lineNumber));
    }
    return static_cast<int>(value);
}

std::vector<domain::ports::ProductRecord> CsvStorage::loadProducts() {
    ScopedInputFile guard(productsPath_);
    std::vector<domain::ports::ProductRecord> records;

    std::string line;
    std::size_t lineNum = 0;
    if (std::getline(guard.stream(), line)) {
        ++lineNum;  // Skip CSV header
    }

    while (std::getline(guard.stream(), line)) {
        ++lineNum;
        line = stripCarriageReturn(line);
        if (line.empty()) {
            continue;
        }
        const std::vector<std::string> cols = parseCsvLine(line);
        if (cols.size() != 6) {
            throw std::runtime_error("CsvStorage: expected 6 columns in products CSV at line " +
                                     std::to_string(lineNum));
        }

        domain::ports::ProductRecord rec;
        rec.sku = cols[0];
        rec.name = cols[1];
        rec.priceCents = parseInt64OrThrow(cols[2], "price_cents", lineNum);
        rec.currency = cols[3];
        rec.physicalStock = parseIntOrThrow(cols[4], "physical_stock", lineNum);
        rec.reservedStock = parseIntOrThrow(cols[5], "reserved_stock", lineNum);

        if (!rec.isValid()) {
            throw std::runtime_error("CsvStorage: invalid product row at line " +
                                     std::to_string(lineNum));
        }
        records.push_back(std::move(rec));
    }
    return records;
}

void CsvStorage::saveProducts(const std::vector<domain::ports::ProductRecord>& products) {
    ScopedOutputFile guard(productsPath_);
    guard.stream() << "sku,name,price_cents,currency,physical_stock,reserved_stock\n";

    for (std::size_t i = 0; i < products.size(); ++i) {
        const auto& p = products[i];
        if (!p.isValid()) {
            throw std::invalid_argument("CsvStorage: refusing to persist invalid product at index " +
                                        std::to_string(i));
        }
        guard.stream() << escapeCsvField(p.sku) << ','
                       << escapeCsvField(p.name) << ','
                       << p.priceCents << ','
                       << escapeCsvField(p.currency) << ','
                       << p.physicalStock << ','
                       << p.reservedStock << '\n';
    }
    if (!guard.stream().good()) {
        throw std::runtime_error("CsvStorage: write error while saving products CSV");
    }
}

std::vector<domain::ports::OrderRecord> CsvStorage::loadOrders() {
    ScopedInputFile guard(ordersPath_);
    std::vector<domain::ports::OrderRecord> records;

    std::string line;
    std::size_t lineNum = 0;
    if (std::getline(guard.stream(), line)) {
        ++lineNum;  // Skip CSV header
    }

    while (std::getline(guard.stream(), line)) {
        ++lineNum;
        line = stripCarriageReturn(line);
        if (line.empty()) {
            continue;
        }
        const std::vector<std::string> cols = parseCsvLine(line);
        if (cols.size() != 7) {
            throw std::runtime_error("CsvStorage: expected 7 columns in orders CSV at line " +
                                     std::to_string(lineNum));
        }

        domain::ports::OrderRecord rec;
        rec.orderId = cols[0];
        rec.customerId = cols[1];
        rec.createdAtEpoch = parseInt64OrThrow(cols[2], "created_at_epoch", lineNum);
        rec.priority = parseIntOrThrow(cols[3], "priority", lineNum);
        rec.totalCents = parseInt64OrThrow(cols[4], "total_cents", lineNum);
        rec.currency = cols[5];
        rec.status = cols[6];

        if (!rec.isValid()) {
            throw std::runtime_error("CsvStorage: invalid order row at line " +
                                     std::to_string(lineNum));
        }
        records.push_back(std::move(rec));
    }
    return records;
}

void CsvStorage::saveOrders(const std::vector<domain::ports::OrderRecord>& orders) {
    ScopedOutputFile guard(ordersPath_);
    guard.stream() << "order_id,customer_id,created_at_epoch,priority,total_cents,currency,status\n";

    for (std::size_t i = 0; i < orders.size(); ++i) {
        const auto& o = orders[i];
        if (!o.isValid()) {
            throw std::invalid_argument("CsvStorage: refusing to persist invalid order at index " +
                                        std::to_string(i));
        }
        guard.stream() << escapeCsvField(o.orderId) << ','
                       << escapeCsvField(o.customerId) << ','
                       << o.createdAtEpoch << ','
                       << o.priority << ','
                       << o.totalCents << ','
                       << escapeCsvField(o.currency) << ','
                       << escapeCsvField(o.status) << '\n';
    }
    if (!guard.stream().good()) {
        throw std::runtime_error("CsvStorage: write error while saving orders CSV");
    }
}

std::vector<domain::ports::PolicyConfigRecord> CsvStorage::loadPolicyConfigs() {
    ScopedInputFile guard(policiesPath_);
    std::vector<domain::ports::PolicyConfigRecord> records;

    std::string line;
    std::size_t lineNum = 0;
    if (std::getline(guard.stream(), line)) {
        ++lineNum;  // Skip CSV header
    }

    while (std::getline(guard.stream(), line)) {
        ++lineNum;
        line = stripCarriageReturn(line);
        if (line.empty()) {
            continue;
        }
        const std::vector<std::string> cols = parseCsvLine(line);
        if (cols.size() != 5) {
            throw std::runtime_error("CsvStorage: expected 5 columns in policies CSV at line " +
                                     std::to_string(lineNum));
        }

        domain::ports::PolicyConfigRecord rec;
        rec.policyId = cols[0];
        rec.type = cols[1];
        rec.paramName = cols[2];
        rec.paramValue = cols[3];
        rec.extraValue = cols[4];

        if (!rec.isValid()) {
            throw std::runtime_error("CsvStorage: invalid policy row at line " +
                                     std::to_string(lineNum));
        }
        records.push_back(std::move(rec));
    }
    return records;
}

void CsvStorage::savePolicyConfigs(const std::vector<domain::ports::PolicyConfigRecord>& configs) {
    ScopedOutputFile guard(policiesPath_);
    guard.stream() << "policy_id,type,param_name,param_value,extra_value\n";

    for (std::size_t i = 0; i < configs.size(); ++i) {
        const auto& c = configs[i];
        if (!c.isValid()) {
            throw std::invalid_argument(
                "CsvStorage: refusing to persist invalid policy config at index " +
                std::to_string(i));
        }
        guard.stream() << escapeCsvField(c.policyId) << ','
                       << escapeCsvField(c.type) << ','
                       << escapeCsvField(c.paramName) << ','
                       << escapeCsvField(c.paramValue) << ','
                       << escapeCsvField(c.extraValue) << '\n';
    }
    if (!guard.stream().good()) {
        throw std::runtime_error("CsvStorage: write error while saving policies CSV");
    }
}

}  // namespace infrastructure
