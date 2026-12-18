#ifndef DOMAIN_PORTS_IPRICING_POLICY_HPP
#define DOMAIN_PORTS_IPRICING_POLICY_HPP

#include <cstdint>
#include <string>

namespace domain::ports {

enum class PolicyCategory {
    Promotion,
    Shipping
};

inline std::string policyCategoryToString(PolicyCategory category) {
    return category == PolicyCategory::Promotion ? "Promotion" : "Shipping";
}

// Invariant: Pure abstract policy interface created by PolicyFactory (SR5).
// Implementations must reject negative subtotals or negative item counts and
// always return a non-negative monetary adjustment in minor units (cents/VND).
class IPricingPolicy {
public:
    virtual ~IPricingPolicy() = default;

    virtual const std::string& policyId() const = 0;
    virtual PolicyCategory category() const = 0;
    virtual std::string describe() const = 0;

    // For Promotion: returns discount amount in [0, subtotalCents].
    // For Shipping : returns shipping fee >= 0.
    virtual std::int64_t calculateAmountCents(std::int64_t subtotalCents, int itemCount) const = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IPRICING_POLICY_HPP
