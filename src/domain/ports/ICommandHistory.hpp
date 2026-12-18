#ifndef DOMAIN_PORTS_ICOMMAND_HISTORY_HPP
#define DOMAIN_PORTS_ICOMMAND_HISTORY_HPP

#include <cstddef>
#include <memory>
#include <string>

namespace domain::ports {

// Invariant: Pure abstract reversible administrative command (SR1).
// Implementations must validate live domain invariants before mutating during execute() or undo().
class IAdminCommand {
public:
    virtual ~IAdminCommand() = default;

    virtual std::string description() const = 0;
    virtual void execute() = 0;
    virtual void undo() = 0;
};

// Invariant: Pure abstract undo/redo history port decoupling Domain Core from DualStack<T>.
class ICommandHistory {
public:
    virtual ~ICommandHistory() = default;

    virtual void executeAndPush(std::unique_ptr<IAdminCommand> command) = 0;
    virtual bool canUndo() const = 0;
    virtual bool canRedo() const = 0;
    virtual std::string undo() = 0;
    virtual std::string redo() = 0;
    virtual std::size_t undoCount() const = 0;
    virtual std::size_t redoCount() const = 0;
    virtual void clear() = 0;
};

}  // namespace domain::ports

#endif  // DOMAIN_PORTS_ICOMMAND_HISTORY_HPP
