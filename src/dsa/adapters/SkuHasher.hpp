#pragma once

#include <cstddef>
#include <string>

#include "domain/Sku.hpp"
#include "dsa/HashTable.hpp"

namespace dsa::adapters {

struct SkuHasher {
    std::size_t operator()(const domain::Sku& sku) const {
        return dsa::DefaultHash<std::string>()(sku.value());
    }
};

}  // namespace dsa::adapters
