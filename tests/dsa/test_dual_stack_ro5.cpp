#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

#include "dsa/DualStack.hpp"

namespace {

int gPassed = 0;

void requireTrue(bool condition, const char* expr, int line) {
    if (!condition) {
        std::cerr << "[FAIL] Line " << line << ": " << expr << "\n";
        std::exit(1);
    }
    ++gPassed;
}

#define CHECK(expr) requireTrue((expr), #expr, __LINE__)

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
    CHECK(threw);
}

void testRuleOfFiveDeepCopyAndMove() {
    dsa::DualStack<std::string> original(4);
    for (int i = 0; i < 12; ++i) {
        original.pushUndo("CMD-" + std::to_string(i));
    }
    CHECK(original.undoSize() == 12);
    CHECK(original.undoCapacity() >= 16);

    original.popUndoToRedo();
    original.popUndoToRedo();
    CHECK(original.undoSize() == 10);
    CHECK(original.redoSize() == 2);
    CHECK(original.topUndo() == "CMD-9");
    CHECK(original.topRedo() == "CMD-10");

    // 1. Copy constructor -> independent buffer
    dsa::DualStack<std::string> copyCtor(original);
    CHECK(copyCtor.keepsPromise());
    CHECK(copyCtor.undoSize() == 10);
    CHECK(copyCtor.redoSize() == 2);
    copyCtor.pushUndo("NEW-ON-COPY");
    CHECK(copyCtor.redoSize() == 0);
    CHECK(original.redoSize() == 2);

    // 2. Copy assignment + self-copy
    dsa::DualStack<std::string> copyAssign(2);
    copyAssign.pushUndo("STALE");
    copyAssign = original;
    CHECK(copyAssign.keepsPromise());
    CHECK(copyAssign.undoSize() == 10);
    CHECK(copyAssign.topUndo() == "CMD-9");
    assignSelfCopy(copyAssign, copyAssign);
    CHECK(copyAssign.keepsPromise());
    CHECK(copyAssign.undoSize() == 10);

    // 3. Move constructor + moved-from reuse
    dsa::DualStack<std::string> movedCtor(std::move(copyAssign));
    CHECK(movedCtor.keepsPromise());
    CHECK(movedCtor.undoSize() == 10);
    CHECK(movedCtor.redoSize() == 2);
    CHECK(copyAssign.keepsPromise());
    CHECK(copyAssign.undoSize() == 0);
    copyAssign.pushUndo("REBORN");
    CHECK(copyAssign.topUndo() == "REBORN");

    // 4. Move assignment + self-move
    dsa::DualStack<std::string> movedAssign(2);
    movedAssign.pushUndo("OLD");
    movedAssign = std::move(movedCtor);
    CHECK(movedAssign.keepsPromise());
    CHECK(movedAssign.undoSize() == 10);
    CHECK(movedAssign.redoSize() == 2);
    CHECK(movedCtor.keepsPromise());
    assignSelfMove(movedAssign, movedAssign);
    CHECK(movedAssign.keepsPromise());
    CHECK(movedAssign.undoSize() == 10);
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
    CHECK(ds.topUndo() == 20);
    CHECK(ds.topRedo() == 30);

    ds.popRedoToUndo();
    CHECK(ds.topUndo() == 30);
    CHECK(!ds.canRedo());

    ds.popUndoToRedo();
    ds.pushUndo(40);
    CHECK(!ds.canRedo());
    CHECK(ds.undoSize() == 3);
}

}  // namespace

int main() {
    testRuleOfFiveDeepCopyAndMove();
    testPopUndoRedoAndErrorBounds();
    std::cout << "[PASS] test_dual_stack_ro5: Passed: " << gPassed << ", Failed: 0\n";
    return 0;
}
