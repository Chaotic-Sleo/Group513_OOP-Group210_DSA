#ifndef INFRASTRUCTURE_CSV_STORAGE_HPP
#define INFRASTRUCTURE_CSV_STORAGE_HPP

#include <string>
#include <vector>

#include "domain/ports/IPersistence.hpp"

namespace infrastructure {

// Invariant: !productsPath_.empty() && !ordersPath_.empty() && !policiesPath_.empty().
// RAII Boundary Contract:
//   - Every file open/close is managed by an internal RAII stream guard so OS file handles
//     are deterministically closed upon scope exit, including during exception unwinding.
//   - Strictly performs bulk load/save ONLY (zero filtering, sorting, or domain logic).
class CsvStorage final : public domain::ports::IPersistence {
public:
    CsvStorage(std::string productsPath, std::string ordersPath, std::string policiesPath);

    bool keepsPromise() const;

    std::vector<domain::ports::ProductRecord> loadProducts() override;
    void saveProducts(const std::vector<domain::ports::ProductRecord>& products) override;

    std::vector<domain::ports::OrderRecord> loadOrders() override;
    void saveOrders(const std::vector<domain::ports::OrderRecord>& orders) override;

    std::vector<domain::ports::PolicyConfigRecord> loadPolicyConfigs() override;
    void savePolicyConfigs(const std::vector<domain::ports::PolicyConfigRecord>& configs) override;

    const std::string& productsPath() const { return productsPath_; }
    const std::string& ordersPath() const { return ordersPath_; }
    const std::string& policiesPath() const { return policiesPath_; }

    // Diagnostic counter verifying RAII handle release (always returns 0 outside active I/O calls).
    static int activeOpenHandles();

private:
    std::string productsPath_;
    std::string ordersPath_;
    std::string policiesPath_;

    static std::string escapeCsvField(const std::string& field);
    static std::vector<std::string> parseCsvLine(const std::string& line);
    static std::int64_t parseInt64OrThrow(const std::string& text,
                                          const std::string& context,
                                          std::size_t lineNumber);
    static int parseIntOrThrow(const std::string& text,
                               const std::string& context,
                               std::size_t lineNumber);
};

}  // namespace infrastructure

#endif  // INFRASTRUCTURE_CSV_STORAGE_HPP
