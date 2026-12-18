#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

#include "dsa/DualStack.hpp"

namespace {

template <typename T>
void assignSelfCopy(dsa::DualStack<T>& target, const dsa::DualStack<T>& alias) {
    target = alias;
}

template <typename T>
void assignSelfMove(dsa::DualStack<T>& target, dsa::DualStack<T>& alias) {
    target = std::move(alias);
}

template <typename Fn>
void expectThrows(Fn&& fn) {
    bool threw = false;
    try {
        fn();
    } catch (const std::exception&) {
        threw = true;
    }
    assert(threw);
}

void testRuleOfFiveDeepCopyAndMove() {
    dsa::DualStack<std::string> original(4);
    for (int i = 0; i < 12; ++i) {
        original.pushUndo("CMD-" + std::to_string(i));
    }
    assert(original.undoSize() == 12);
    assert(original.undoCapacity() >= 16);

    original.popUndoToRedo();
    original.popUndoToRedo();
    assert(original.undoSize() == 10);
    assert(original.redoSize() == 2);
    assert(original.topUndo() == "CMD-9");
    assert(original.topRedo() == "CMD-10");

    // 1. Copy constructor -> independent buffer
    dsa::DualStack<std::string> copyCtor(original);
    assert(copyCtor.keepsPromise());
    assert(copyCtor.undoSize() == 10);
    assert(copyCtor.redoSize() == 2);
    copyCtor.pushUndo("NEW-ON-COPY");
    assert(copyCtor.redoSize() == 0);
    assert(original.redoSize() == 2);

    // 2. Copy assignment + self-copy
    dsa::DualStack<std::string> copyAssign(2);
    copyAssign.pushUndo("STALE");
    copyAssign = original;
    assert(copyAssign.keepsPromise());
    assert(copyAssign.undoSize() == 10);
    assert(copyAssign.topUndo() == "CMD-9");
    assignSelfCopy(copyAssign, copyAssign);
    assert(copyAssign.keepsPromise());
    assert(copyAssign.undoSize() == 10);

    // 3. Move constructor + moved-from reuse
    dsa::DualStack<std::string> movedCtor(std::move(copyAssign));
    assert(movedCtor.keepsPromise());
    assert(movedCtor.undoSize() == 10);
    assert(movedCtor.redoSize() == 2);
    assert(copyAssign.keepsPromise());
    assert(copyAssign.undoSize() == 0);
    copyAssign.pushUndo("REBORN");
    assert(copyAssign.topUndo() == "REBORN");

    // 4. Move assignment + self-move
    dsa::DualStack<std::string> movedAssign(2);
    movedAssign.pushUndo("OLD");
    movedAssign = std::move(movedCtor);
    assert(movedAssign.keepsPromise());
    assert(movedAssign.undoSize() == 10);
    assert(movedAssign.redoSize() == 2);
    assert(movedCtor.keepsPromise());
    assignSelfMove(movedAssign, movedAssign);
    assert(movedAssign.keepsPromise());
    assert(movedAssign.undoSize() == 10);
}

void testPopUndoRedoAndErrorBounds() {
    dsa::DualStack<int> ds(2);
    expectThrows([&]() { ds.popUndoToRedo(); });
    expectThrows([&]() { ds.popRedoToUndo(); });
    expectThrows([&]() { ds.topUndo(); });
    expectThrows([&]() { ds.topRedo(); });

    ds.pushUndo(10);
    ds.pushUndo(20);
    ds.pushUndo(30);
    ds.popUndoToRedo();
    assert(ds.topUndo() == 20);
    assert(ds.topRedo() == 30);

    ds.popRedoToUndo();
    assert(ds.topUndo() == 30);
    assert(!ds.canRedo());

    ds.popUndoToRedo();
    ds.pushUndo(40);
    assert(!ds.canRedo());
    assert(ds.undoSize() == 3);
}

}  // namespace

int main() {
    testRuleOfFiveDeepCopyAndMove();
    testPopUndoRedoAndErrorBounds();
    std::cout << "[PASS] test_dual_stack_ro5: all Rule of Five and DualStack tests passed.\n";
    return 0;
}
