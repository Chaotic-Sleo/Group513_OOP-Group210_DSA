#ifndef TESTS_FAKES_IN_MEMORY_STORAGE_HPP
#define TESTS_FAKES_IN_MEMORY_STORAGE_HPP

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "domain/ports/IPersistence.hpp"

namespace tests::fakes {

// Hand-written InMemoryStorage fake implementing domain::ports::IPersistence.
// Replaces disk CSV I/O in fast unit tests and supports fault injection for exception-safety checks.
class InMemoryStorage final : public domain::ports::IPersistence {
public:
    std::vector<domain::ports::ProductRecord> loadProducts() override {
        ++loadCallCount_;
        if (failOnLoad_) {
            throw std::runtime_error("InMemoryStorage: simulated load failure");
        }
        return products_;
    }

    void saveProducts(const std::vector<domain::ports::ProductRecord>& products) override {
        ++saveCallCount_;
        if (failOnSave_) {
            throw std::runtime_error("InMemoryStorage: simulated save failure");
        }
        for (const auto& p : products) {
            if (!p.isValid()) {
                throw std::invalid_argument("InMemoryStorage: invalid product record");
            }
        }
        products_ = products;
    }

    std::vector<domain::ports::OrderRecord> loadOrders() override {
        ++loadCallCount_;
        if (failOnLoad_) {
            throw std::runtime_error("InMemoryStorage: simulated load failure");
        }
        return orders_;
    }

    void saveOrders(const std::vector<domain::ports::OrderRecord>& orders) override {
        ++saveCallCount_;
        if (failOnSave_) {
            throw std::runtime_error("InMemoryStorage: simulated save failure");
        }
        for (const auto& o : orders) {
            if (!o.isValid()) {
                throw std::invalid_argument("InMemoryStorage: invalid order record");
            }
        }
        orders_ = orders;
    }

    std::vector<domain::ports::PolicyConfigRecord> loadPolicyConfigs() override {
        ++loadCallCount_;
        if (failOnLoad_) {
            throw std::runtime_error("InMemoryStorage: simulated load failure");
        }
        return policies_;
    }

    void savePolicyConfigs(const std::vector<domain::ports::PolicyConfigRecord>& configs) override {
        ++saveCallCount_;
        if (failOnSave_) {
            throw std::runtime_error("InMemoryStorage: simulated save failure");
        }
        for (const auto& c : configs) {
            if (!c.isValid()) {
                throw std::invalid_argument("InMemoryStorage: invalid policy config record");
            }
        }
        policies_ = configs;
    }

    void seedProducts(std::vector<domain::ports::ProductRecord> products) {
        products_ = std::move(products);
    }

    void seedOrders(std::vector<domain::ports::OrderRecord> orders) {
        orders_ = std::move(orders);
    }

    void seedPolicies(std::vector<domain::ports::PolicyConfigRecord> policies) {
        policies_ = std::move(policies);
    }

    void setFailOnLoad(bool fail) { failOnLoad_ = fail; }
    void setFailOnSave(bool fail) { failOnSave_ = fail; }

    std::size_t loadCallCount() const { return loadCallCount_; }
    std::size_t saveCallCount() const { return saveCallCount_; }

    const std::vector<domain::ports::ProductRecord>& storedProducts() const { return products_; }
    const std::vector<domain::ports::OrderRecord>& storedOrders() const { return orders_; }
    const std::vector<domain::ports::PolicyConfigRecord>& storedPolicies() const {
        return policies_;
    }

    void clear() {
        products_.clear();
        orders_.clear();
        policies_.clear();
        loadCallCount_ = 0;
        saveCallCount_ = 0;
        failOnLoad_ = false;
        failOnSave_ = false;
    }

private:
    std::vector<domain::ports::ProductRecord> products_;
    std::vector<domain::ports::OrderRecord> orders_;
    std::vector<domain::ports::PolicyConfigRecord> policies_;
    std::size_t loadCallCount_ = 0;
    std::size_t saveCallCount_ = 0;
    bool failOnLoad_ = false;
    bool failOnSave_ = false;
};

}  // namespace tests::fakes

#endif  // TESTS_FAKES_IN_MEMORY_STORAGE_HPP
