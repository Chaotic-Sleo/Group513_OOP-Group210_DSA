#ifndef TESTS_FAKES_SPY_LOGGER_HPP
#define TESTS_FAKES_SPY_LOGGER_HPP

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "domain/ports/IAuditLogger.hpp"

namespace tests::fakes {

// Hand-written SpyLogger implementing domain::ports::IAuditLogger.
// Captures audit entries in RAM so unit tests can assert exact logged timestamps/actions without I/O.
class SpyLogger final : public domain::ports::IAuditLogger {
public:
    void record(const domain::ports::AuditEntry& entry) override {
        if (shouldFail_) {
            throw std::runtime_error("SpyLogger: simulated audit write failure");
        }
        entries_.push_back(entry);
    }

    void flush() override {
        if (shouldFail_) {
            throw std::runtime_error("SpyLogger: simulated audit flush failure");
        }
        ++flushCount_;
    }

    void setShouldFail(bool fail) { shouldFail_ = fail; }

    std::size_t entryCount() const { return entries_.size(); }
    std::size_t flushCount() const { return flushCount_; }
    const std::vector<domain::ports::AuditEntry>& entries() const { return entries_; }

    const domain::ports::AuditEntry& lastEntry() const {
        if (entries_.empty()) {
            throw std::out_of_range("SpyLogger: no entries recorded");
        }
        return entries_.back();
    }

    bool containsAction(const std::string& action) const {
        for (const auto& entry : entries_) {
            if (entry.action() == action) {
                return true;
            }
        }
        return false;
    }

    void clear() {
        entries_.clear();
        flushCount_ = 0;
        shouldFail_ = false;
    }

private:
    std::vector<domain::ports::AuditEntry> entries_;
    std::size_t flushCount_ = 0;
    bool shouldFail_ = false;
};

}  // namespace tests::fakes

#endif  // TESTS_FAKES_SPY_LOGGER_HPP
