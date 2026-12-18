#ifndef DOMAIN_PORTS_ICLOCK_HPP
#define DOMAIN_PORTS_ICLOCK_HPP

#include <cstdint>

namespace domain::ports {

// Invariant: Pure abstract clock port decoupling Domain Core from <chrono> / system wall-clock.
// Implementations must return non-negative Unix epoch timestamps in seconds.
class IClock {
public:
    virtual ~IClock() = default;
    virtual std::int64_t nowEpochSeconds() const = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_ICLOCK_HPP
