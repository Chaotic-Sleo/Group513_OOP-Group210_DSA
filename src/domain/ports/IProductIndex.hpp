#pragma once

#include <cstddef>

#include "domain/Product.hpp"
#include "domain/Sku.hpp"

namespace domain::ports {

// Pure Abstract Interface separating OOP Domain Core from DSA index implementations.
class IProductIndex {
public:
    virtual ~IProductIndex() = default;

    virtual bool insert(Product product) = 0;
    virtual const Product* find(const Sku& sku) const = 0;
    virtual Product* findMutable(const Sku& sku) = 0;
    virtual bool contains(const Sku& sku) const = 0;
    virtual bool remove(const Sku& sku) = 0;
    virtual std::size_t size() const = 0;
};

}  // namespace domain::ports
