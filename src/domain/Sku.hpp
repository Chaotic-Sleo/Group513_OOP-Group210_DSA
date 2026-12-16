#pragma once

#include <string>

namespace domain {

// Invariant: value_ is non-empty, trimmed, uppercase ASCII containing only [A-Z0-9_-] with no internal whitespace.
class Sku {
public:
    explicit Sku(std::string raw);

    const std::string& value() const;

private:
    bool keepsPromise() const;
    static bool isAsciiWhitespace(char ch);
    static bool isAllowedChar(char ch);
    static std::string normalizeAndValidate(std::string raw);

    std::string value_;
};

bool operator==(const Sku& lhs, const Sku& rhs);
bool operator!=(const Sku& lhs, const Sku& rhs);
bool operator<(const Sku& lhs, const Sku& rhs);

}  // namespace domain
