#pragma once

#include <cstddef>
#include <cstdint>

#include "domain/Sku.hpp"

namespace dsa::adapters {

struct SkuHasher {
    std::size_t operator()(const domain::Sku& sku) const noexcept {
        std::uint64_t hash = 14695981039346656037ULL;
        for (unsigned char ch : sku.value()) {
            hash ^= static_cast<std::uint64_t>(ch);
            hash *= 1099511628211ULL;
        }
        return static_cast<std::size_t>(hash);
    }
};

}  // namespace dsa::adapters
