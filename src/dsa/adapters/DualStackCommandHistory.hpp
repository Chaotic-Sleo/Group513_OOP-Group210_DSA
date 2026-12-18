#ifndef DSA_ADAPTERS_DUAL_STACK_COMMAND_HISTORY_HPP
#define DSA_ADAPTERS_DUAL_STACK_COMMAND_HISTORY_HPP

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "domain/ports/ICommandHistory.hpp"
#include "dsa/DualStack.hpp"

namespace dsa::adapters {

// Adapter bridging dsa::DualStack<std::unique_ptr<IAdminCommand>> to ICommandHistory (SR1).
// Guarantees strong exception safety: if execute() or undo() rejects an invariant violation,
// the history stacks remain untouched so rejected commands stay in place.
class DualStackCommandHistory : public domain::ports::ICommandHistory {
public:
    explicit DualStackCommandHistory(std::size_t initialCapacity = 16)
        : stacks_(initialCapacity) {}

    void executeAndPush(std::unique_ptr<domain::ports::IAdminCommand> command) override {
        if (!command) {
            throw std::invalid_argument("DualStackCommandHistory: command cannot be null");
        }
        command->execute();
        stacks_.pushUndo(std::move(command));
    }

    bool canUndo() const override {
        return stacks_.canUndo();
    }

    bool canRedo() const override {
        return stacks_.canRedo();
    }

    std::string undo() override {
        if (!stacks_.canUndo()) {
            throw std::out_of_range("DualStackCommandHistory::undo: no commands to undo");
        }
        // Validate and mutate live domain state BEFORE shifting the command to redo stack.
        stacks_.topUndo()->undo();
        std::string desc = stacks_.topUndo()->description();
        stacks_.popUndoToRedo();
        return desc;
    }

    std::string redo() override {
        if (!stacks_.canRedo()) {
            throw std::out_of_range("DualStackCommandHistory::redo: no commands to redo");
        }
        stacks_.topRedo()->execute();
        std::string desc = stacks_.topRedo()->description();
        stacks_.popRedoToUndo();
        return desc;
    }

    std::size_t undoCount() const override {
        return stacks_.undoSize();
    }

    std::size_t redoCount() const override {
        return stacks_.redoSize();
    }

    void clear() override {
        stacks_.clear();
    }

private:
    DualStack<std::unique_ptr<domain::ports::IAdminCommand>> stacks_;
};

}  // namespace dsa::adapters

#endif  // DSA_ADAPTERS_DUAL_STACK_COMMAND_HISTORY_HPP
