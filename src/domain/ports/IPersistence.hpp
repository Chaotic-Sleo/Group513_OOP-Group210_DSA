#ifndef DOMAIN_PORTS_IPERSISTENCE_HPP
#define DOMAIN_PORTS_IPERSISTENCE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace domain::ports {

// Pure data transfer record for bulk loading/saving products (no business methods or queries).
// Invariant (when valid): !sku.empty() && !name.empty() && priceCents >= 0 && !currency.empty()
//                         && physicalStock >= reservedStock && reservedStock >= 0.
struct ProductRecord {
    std::string sku;
    std::string name;
    std::int64_t priceCents = 0;
    std::string currency = "VND";
    int physicalStock = 0;
    int reservedStock = 0;

    bool isValid() const {
        return !sku.empty() && !name.empty() && priceCents >= 0 && !currency.empty() &&
               reservedStock >= 0 && physicalStock >= reservedStock;
    }
};

inline bool operator==(const ProductRecord& lhs, const ProductRecord& rhs) {
    return lhs.sku == rhs.sku && lhs.name == rhs.name && lhs.priceCents == rhs.priceCents &&
           lhs.currency == rhs.currency && lhs.physicalStock == rhs.physicalStock &&
           lhs.reservedStock == rhs.reservedStock;
}

inline bool operator!=(const ProductRecord& lhs, const ProductRecord& rhs) {
    return !(lhs == rhs);
}

// Pure data transfer record for bulk loading/saving orders.
// Invariant (when valid): !orderId.empty() && !customerId.empty() && createdAtEpoch >= 0
//                         && totalCents >= 0 && !currency.empty() && !status.empty().
struct OrderRecord {
    std::string orderId;
    std::string customerId;
    std::int64_t createdAtEpoch = 0;
    int priority = 0;
    std::int64_t totalCents = 0;
    std::string currency = "VND";
    std::string status = "Draft";

    bool isValid() const {
        return !orderId.empty() && !customerId.empty() && createdAtEpoch >= 0 &&
               totalCents >= 0 && !currency.empty() && !status.empty();
    }
};

inline bool operator==(const OrderRecord& lhs, const OrderRecord& rhs) {
    return lhs.orderId == rhs.orderId && lhs.customerId == rhs.customerId &&
           lhs.createdAtEpoch == rhs.createdAtEpoch && lhs.priority == rhs.priority &&
           lhs.totalCents == rhs.totalCents && lhs.currency == rhs.currency &&
           lhs.status == rhs.status;
}

inline bool operator!=(const OrderRecord& lhs, const OrderRecord& rhs) {
    return !(lhs == rhs);
}

// Pure data transfer record for policy configuration entries (SR5).
// Invariant (when valid): !policyId.empty() && !type.empty() && !paramValue.empty().
struct PolicyConfigRecord {
    std::string policyId;
    std::string type;
    std::string paramName;
    std::string paramValue;
    std::string extraValue;

    bool isValid() const {
        return !policyId.empty() && !type.empty() && !paramValue.empty();
    }
};

inline bool operator==(const PolicyConfigRecord& lhs, const PolicyConfigRecord& rhs) {
    return lhs.policyId == rhs.policyId && lhs.type == rhs.type &&
           lhs.paramName == rhs.paramName && lhs.paramValue == rhs.paramValue &&
           lhs.extraValue == rhs.extraValue;
}

inline bool operator!=(const PolicyConfigRecord& lhs, const PolicyConfigRecord& rhs) {
    return !(lhs == rhs);
}

// Invariant: Pure abstract persistence port.
// Boundary Contract (OOP & DSA Section 7.3): Implementations ONLY bulk-load and bulk-save records;
// they MUST NEVER execute filtering, sorting, lookup queries, or business validation rules.
class IPersistence {
public:
    virtual ~IPersistence() = default;

    virtual std::vector<ProductRecord> loadProducts() = 0;
    virtual void saveProducts(const std::vector<ProductRecord>& products) = 0;

    virtual std::vector<OrderRecord> loadOrders() = 0;
    virtual void saveOrders(const std::vector<OrderRecord>& orders) = 0;

    virtual std::vector<PolicyConfigRecord> loadPolicyConfigs() = 0;
    virtual void savePolicyConfigs(const std::vector<PolicyConfigRecord>& configs) = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IPERSISTENCE_HPP
