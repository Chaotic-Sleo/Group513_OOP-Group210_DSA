#include "domain/PolicyFactory.hpp"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <limits>
#include <stdexcept>
#include <utility>

namespace domain {

namespace {

void validatePricingInputs(std::int64_t subtotalCents, int itemCount) {
    if (subtotalCents < 0) {
        throw std::invalid_argument("Subtotal cannot be negative");
    }
    if (itemCount < 0) {
        throw std::invalid_argument("Item count cannot be negative");
    }
}

std::string trimCopy(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(start, end - start);
}

}  // namespace

// --- PercentageDiscountPolicy ---

PercentageDiscountPolicy::PercentageDiscountPolicy(std::string policyId, int discountPercent)
    : policyId_(std::move(policyId)), discountPercent_(discountPercent) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (discountPercent_ < 1 || discountPercent_ > 90) {
        throw std::invalid_argument("Percentage discount must be between 1 and 90");
    }
    assert(keepsPromise());
}

bool PercentageDiscountPolicy::keepsPromise() const {
    return !policyId_.empty() && discountPercent_ >= 1 && discountPercent_ <= 90;
}

std::string PercentageDiscountPolicy::describe() const {
    return "PercentageDiscount(" + policyId_ + ": " + std::to_string(discountPercent_) + "%)";
}

std::int64_t PercentageDiscountPolicy::calculateAmountCents(std::int64_t subtotalCents,
                                                            int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    return (subtotalCents * static_cast<std::int64_t>(discountPercent_)) / 100;
}

// --- FixedAmountDiscountPolicy ---

FixedAmountDiscountPolicy::FixedAmountDiscountPolicy(std::string policyId,
                                                     std::int64_t discountCents,
                                                     std::int64_t minSubtotalCents)
    : policyId_(std::move(policyId)),
      discountCents_(discountCents),
      minSubtotalCents_(minSubtotalCents) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (discountCents_ <= 0) {
        throw std::invalid_argument("Fixed discount amount must be positive");
    }
    if (minSubtotalCents_ < 0) {
        throw std::invalid_argument("Minimum subtotal cannot be negative");
    }
    assert(keepsPromise());
}

bool FixedAmountDiscountPolicy::keepsPromise() const {
    return !policyId_.empty() && discountCents_ > 0 && minSubtotalCents_ >= 0;
}

std::string FixedAmountDiscountPolicy::describe() const {
    return "FixedDiscount(" + policyId_ + ": -" + std::to_string(discountCents_) + " min=" +
           std::to_string(minSubtotalCents_) + ")";
}

std::int64_t FixedAmountDiscountPolicy::calculateAmountCents(std::int64_t subtotalCents,
                                                             int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    if (subtotalCents < minSubtotalCents_) {
        return 0;
    }
    return std::min(discountCents_, subtotalCents);
}

// --- BulkTierDiscountPolicy ---

BulkTierDiscountPolicy::BulkTierDiscountPolicy(std::string policyId,
                                               int minItemCount,
                                               int discountPercent)
    : policyId_(std::move(policyId)),
      minItemCount_(minItemCount),
      discountPercent_(discountPercent) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (minItemCount_ < 2) {
        throw std::invalid_argument("Bulk tier minimum item count must be >= 2");
    }
    if (discountPercent_ < 1 || discountPercent_ > 90) {
        throw std::invalid_argument("Bulk tier discount percent must be between 1 and 90");
    }
    assert(keepsPromise());
}

bool BulkTierDiscountPolicy::keepsPromise() const {
    return !policyId_.empty() && minItemCount_ >= 2 && discountPercent_ >= 1 &&
           discountPercent_ <= 90;
}

std::string BulkTierDiscountPolicy::describe() const {
    return "BulkTierDiscount(" + policyId_ + ": >=" + std::to_string(minItemCount_) + " items -> " +
           std::to_string(discountPercent_) + "%)";
}

std::int64_t BulkTierDiscountPolicy::calculateAmountCents(std::int64_t subtotalCents,
                                                          int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    if (itemCount < minItemCount_) {
        return 0;
    }
    return (subtotalCents * static_cast<std::int64_t>(discountPercent_)) / 100;
}

// --- FlatShippingPolicy ---

FlatShippingPolicy::FlatShippingPolicy(std::string policyId, std::int64_t feeCents)
    : policyId_(std::move(policyId)), feeCents_(feeCents) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (feeCents_ < 0) {
        throw std::invalid_argument("Shipping fee cannot be negative");
    }
    assert(keepsPromise());
}

bool FlatShippingPolicy::keepsPromise() const {
    return !policyId_.empty() && feeCents_ >= 0;
}

std::string FlatShippingPolicy::describe() const {
    return "FlatShipping(" + policyId_ + ": fee=" + std::to_string(feeCents_) + ")";
}

std::int64_t FlatShippingPolicy::calculateAmountCents(std::int64_t subtotalCents,
                                                      int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    return feeCents_;
}

// --- FreeShippingThresholdPolicy ---

FreeShippingThresholdPolicy::FreeShippingThresholdPolicy(std::string policyId,
                                                         std::int64_t baseFeeCents,
                                                         std::int64_t freeThresholdCents)
    : policyId_(std::move(policyId)),
      baseFeeCents_(baseFeeCents),
      freeThresholdCents_(freeThresholdCents) {
    if (policyId_.empty()) {
        throw std::invalid_argument("Policy ID cannot be empty");
    }
    if (baseFeeCents_ < 0) {
        throw std::invalid_argument("Base shipping fee cannot be negative");
    }
    if (freeThresholdCents_ <= 0) {
        throw std::invalid_argument("Free shipping threshold must be positive");
    }
    assert(keepsPromise());
}

bool FreeShippingThresholdPolicy::keepsPromise() const {
    return !policyId_.empty() && baseFeeCents_ >= 0 && freeThresholdCents_ > 0;
}

std::string FreeShippingThresholdPolicy::describe() const {
    return "FreeShippingThreshold(" + policyId_ + ": base=" + std::to_string(baseFeeCents_) +
           ", free>=" + std::to_string(freeThresholdCents_) + ")";
}

std::int64_t FreeShippingThresholdPolicy::calculateAmountCents(std::int64_t subtotalCents,
                                                               int itemCount) const {
    validatePricingInputs(subtotalCents, itemCount);
    return subtotalCents >= freeThresholdCents_ ? 0 : baseFeeCents_;
}

// --- PolicyFactory ---

PolicyFactory::PolicyFactory() {
    registerPolicyType("percentage_discount", [](const ports::PolicyConfigRecord& cfg) {
        const int percent = parseStrictInt(cfg.paramValue, "discountPercent");
        return std::make_unique<PercentageDiscountPolicy>(cfg.policyId, percent);
    });

    registerPolicyType("fixed_discount", [](const ports::PolicyConfigRecord& cfg) {
        const std::int64_t amount = parseStrictInt64(cfg.paramValue, "discountCents");
        const std::int64_t minSub =
            cfg.extraValue.empty() ? 0 : parseStrictInt64(cfg.extraValue, "minSubtotalCents");
        return std::make_unique<FixedAmountDiscountPolicy>(cfg.policyId, amount, minSub);
    });

    registerPolicyType("bulk_tier_discount", [](const ports::PolicyConfigRecord& cfg) {
        const int minItems = parseStrictInt(cfg.paramValue, "minItemCount");
        const int percent = parseStrictInt(cfg.extraValue, "discountPercent");
        return std::make_unique<BulkTierDiscountPolicy>(cfg.policyId, minItems, percent);
    });

    registerPolicyType("flat_shipping", [](const ports::PolicyConfigRecord& cfg) {
        const std::int64_t fee = parseStrictInt64(cfg.paramValue, "feeCents");
        return std::make_unique<FlatShippingPolicy>(cfg.policyId, fee);
    });

    registerPolicyType("free_shipping_threshold", [](const ports::PolicyConfigRecord& cfg) {
        const std::int64_t baseFee = parseStrictInt64(cfg.paramValue, "baseFeeCents");
        const std::int64_t threshold = parseStrictInt64(cfg.extraValue, "freeThresholdCents");
        return std::make_unique<FreeShippingThresholdPolicy>(cfg.policyId, baseFee, threshold);
    });

    assert(keepsPromise());
}

bool PolicyFactory::keepsPromise() const {
    for (const auto& entry : creators_) {
        if (entry.first.empty() || !entry.second) {
            return false;
        }
    }
    return true;
}

void PolicyFactory::registerPolicyType(const std::string& typeKey, CreatorFn creator) {
    const std::string normalized = normalizeKey(typeKey);
    if (normalized.empty()) {
        throw std::invalid_argument("Policy type key cannot be empty");
    }
    if (!creator) {
        throw std::invalid_argument("Policy creator callback cannot be empty");
    }
    creators_[normalized] = std::move(creator);
    assert(keepsPromise());
}

bool PolicyFactory::supportsType(const std::string& typeKey) const {
    const std::string normalized = normalizeKey(typeKey);
    return creators_.find(normalized) != creators_.end();
}

std::unique_ptr<ports::IPricingPolicy> PolicyFactory::create(
    const ports::PolicyConfigRecord& config) const {
    if (!config.isValid()) {
        throw std::invalid_argument("Invalid policy configuration record");
    }
    const std::string normalizedType = normalizeKey(config.type);
    const auto it = creators_.find(normalizedType);
    if (it == creators_.end()) {
        throw std::invalid_argument("Unsupported policy type: " + config.type);
    }
    return it->second(config);
}

std::unique_ptr<ports::IPricingPolicy> PolicyFactory::createFromLine(
    const std::string& configLine) const {
    const ports::PolicyConfigRecord record = parseConfigLine(configLine);
    return create(record);
}

std::vector<std::unique_ptr<ports::IPricingPolicy>> PolicyFactory::createAll(
    const std::vector<ports::PolicyConfigRecord>& configs) const {
    std::vector<std::unique_ptr<ports::IPricingPolicy>> policies;
    policies.reserve(configs.size());
    for (const auto& cfg : configs) {
        policies.push_back(create(cfg));
    }
    return policies;
}

ports::PolicyConfigRecord PolicyFactory::parseConfigLine(const std::string& configLine) {
    const std::string trimmed = trimCopy(configLine);
    if (trimmed.empty()) {
        throw std::invalid_argument("Policy configuration line cannot be empty");
    }

    std::vector<std::string> fields;
    std::size_t start = 0;
    while (start <= trimmed.size()) {
        const std::size_t comma = trimmed.find(',', start);
        if (comma == std::string::npos) {
            fields.push_back(trimCopy(trimmed.substr(start)));
            break;
        }
        fields.push_back(trimCopy(trimmed.substr(start, comma - start)));
        start = comma + 1;
    }

    if (fields.size() < 4 || fields.size() > 5) {
        throw std::invalid_argument(
            "Policy config line must have 4 or 5 comma-separated fields: "
            "policy_id,type,param_name,param_value[,extra_value]");
    }

    ports::PolicyConfigRecord record;
    record.policyId = fields[0];
    record.type = fields[1];
    record.paramName = fields[2];
    record.paramValue = fields[3];
    if (fields.size() == 5) {
        record.extraValue = fields[4];
    }

    if (!record.isValid()) {
        throw std::invalid_argument("Parsed policy configuration record is incomplete");
    }
    return record;
}

std::string PolicyFactory::normalizeKey(const std::string& raw) {
    const std::string trimmed = trimCopy(raw);
    std::string out;
    out.reserve(trimmed.size());
    for (const char ch : trimmed) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return out;
}

std::int64_t PolicyFactory::parseStrictInt64(const std::string& raw,
                                             const std::string& fieldName) {
    const std::string trimmed = trimCopy(raw);
    if (trimmed.empty()) {
        throw std::invalid_argument("Missing integer field: " + fieldName);
    }
    std::size_t processed = 0;
    long long parsed = 0;
    try {
        parsed = std::stoll(trimmed, &processed);
    } catch (const std::exception&) {
        throw std::invalid_argument("Invalid integer value for " + fieldName + ": " + raw);
    }
    if (processed != trimmed.size()) {
        throw std::invalid_argument("Trailing characters in integer field " + fieldName + ": " +
                                    raw);
    }
    return static_cast<std::int64_t>(parsed);
}

int PolicyFactory::parseStrictInt(const std::string& raw, const std::string& fieldName) {
    const std::int64_t value = parseStrictInt64(raw, fieldName);
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) {
        throw std::invalid_argument("Integer overflow for " + fieldName + ": " + raw);
    }
    return static_cast<int>(value);
}

}  // namespace domain
