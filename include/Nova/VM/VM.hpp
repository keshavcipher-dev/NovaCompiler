// ============================================================================
// Nova Compiler — Virtual Machine Header
// ============================================================================
// Defines the stack VM execution engine, call frames, globals registers,
// and stack manipulation routines.
// ============================================================================

#ifndef NOVA_VM_VM_HPP
#define NOVA_VM_VM_HPP

#include <Nova/VM/Chunk.hpp>
#include <Nova/Interpreter/Value.hpp>

#include <vector>
#include <unordered_map>
#include <string>
#include <memory>

namespace Nova {

enum class InterpretResult {
    INTERPRET_OK,
    INTERPRET_RUNTIME_ERROR
};

struct CallFrame {
    std::shared_ptr<BytecodeFunction> function;
    const uint8_t* ip = nullptr;
    std::size_t slots = 0;              // Stack index where locals start
};

class VM {
public:
    VM();

    /// Run a compiled bytecode Chunk in the Virtual Machine.
    InterpretResult interpret(const Chunk& chunk);

    // Stack operations
    void push(Value value);
    Value pop();
    [[nodiscard]] const Value& peek(int distance) const;

private:
    /// Main VM execution loop.
    InterpretResult run();

    /// Raise a runtime error with message context.
    void runtimeError(const std::string& message);

    /// Disassemble a single instruction for trace logging.
    std::size_t disassembleInstruction(const Chunk& chunk, std::size_t offset);

    // -- State --
    std::vector<CallFrame> frames_;
    std::vector<Value> stack_;
    std::unordered_map<std::string, Value> globals_;
};

} // namespace Nova

#endif // NOVA_VM_VM_HPP
