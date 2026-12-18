#ifndef DOMAIN_PORTS_IAUDIT_LOGGER_HPP
#define DOMAIN_PORTS_IAUDIT_LOGGER_HPP

#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace domain::ports {

// Invariant: timestampEpoch_ >= 0 && !actor_.empty() && !action_.empty() && !targetId_.empty().
class AuditEntry {
public:
    AuditEntry(std::int64_t timestampEpoch,
               const std::string& actor,
               const std::string& action,
               const std::string& targetId,
               const std::string& detail = "")
        : timestampEpoch_(timestampEpoch),
          actor_(actor),
          action_(action),
          targetId_(targetId),
          detail_(detail) {
        if (timestampEpoch_ < 0) {
            throw std::invalid_argument("Audit timestamp cannot be negative");
        }
        if (actor_.empty()) {
            throw std::invalid_argument("Audit actor cannot be empty");
        }
        if (action_.empty()) {
            throw std::invalid_argument("Audit action cannot be empty");
        }
        if (targetId_.empty()) {
            throw std::invalid_argument("Audit target ID cannot be empty");
        }
        assert(keepsPromise());
    }

    bool keepsPromise() const {
        return timestampEpoch_ >= 0 && !actor_.empty() && !action_.empty() && !targetId_.empty();
    }

    std::int64_t timestampEpoch() const { return timestampEpoch_; }
    const std::string& actor() const { return actor_; }
    const std::string& action() const { return action_; }
    const std::string& targetId() const { return targetId_; }
    const std::string& detail() const { return detail_; }

private:
    std::int64_t timestampEpoch_;
    std::string actor_;
    std::string action_;
    std::string targetId_;
    std::string detail_;
};

inline bool operator==(const AuditEntry& lhs, const AuditEntry& rhs) {
    return lhs.timestampEpoch() == rhs.timestampEpoch() &&
           lhs.actor() == rhs.actor() &&
           lhs.action() == rhs.action() &&
           lhs.targetId() == rhs.targetId() &&
           lhs.detail() == rhs.detail();
}

inline bool operator!=(const AuditEntry& lhs, const AuditEntry& rhs) {
    return !(lhs == rhs);
}

// Invariant: Pure abstract audit logger port decoupling Domain Core from file/console I/O.
class IAuditLogger {
public:
    virtual ~IAuditLogger() = default;
    virtual void record(const AuditEntry& entry) = 0;
    virtual void flush() = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_IAUDIT_LOGGER_HPP
