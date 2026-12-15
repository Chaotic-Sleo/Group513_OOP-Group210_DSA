#ifndef DOMAIN_PORTS_INOTIFIER_HPP
#define DOMAIN_PORTS_INOTIFIER_HPP

#include <string>

namespace domain::ports {

// Invariant: Pure abstract interface decoupling Domain Core from delivery I/O (console, file, fake).
class INotifier {
public:
    virtual ~INotifier() = default;
    virtual void send(const std::string& recipient, const std::string& message) = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_INOTIFIER_HPP
