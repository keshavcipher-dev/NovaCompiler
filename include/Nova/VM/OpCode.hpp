// ============================================================================
// Nova Compiler — Virtual Machine Opcodes
// ============================================================================
// Defines the Instruction Set Architecture (ISA) for the stack-based VM.
// ============================================================================

#ifndef NOVA_VM_OPCODE_HPP
#define NOVA_VM_OPCODE_HPP

#include <cstdint>

namespace Nova {

enum class OpCode : uint8_t {
    OP_CONSTANT,      // Load value from constant pool: [OP_CONSTANT, index]
    OP_VOID,          // Push void
    OP_TRUE,          // Push true
    OP_FALSE,         // Push false
    OP_POP,           // Pop top of stack and discard

    OP_GET_LOCAL,     // Read local variable slot: [OP_GET_LOCAL, slot]
    OP_SET_LOCAL,     // Write local variable slot: [OP_SET_LOCAL, slot]
    OP_DEFINE_GLOBAL, // Define global variable: [OP_DEFINE_GLOBAL, name_index]
    OP_GET_GLOBAL,    // Read global variable: [OP_GET_GLOBAL, name_index]
    OP_SET_GLOBAL,    // Write global variable: [OP_SET_GLOBAL, name_index]

    OP_ADD,           // Pop two, add, push result
    OP_SUBTRACT,      // Pop two, subtract, push result
    OP_MULTIPLY,      // Pop two, multiply, push result
    OP_DIVIDE,        // Pop two, divide, push result
    OP_MODULO,        // Pop two, modulo, push result
    OP_NEGATE,        // Negate top of stack
    OP_NOT,           // Boolean NOT top of stack

    OP_EQUAL,         // Pop two, compare, push boolean result
    OP_NOT_EQUAL,     // Pop two, compare, push boolean result
    OP_GREATER,       // Pop two, compare, push boolean result
    OP_GREATER_EQUAL, // Pop two, compare, push boolean result
    OP_LESS,          // Pop two, compare, push boolean result
    OP_LESS_EQUAL,    // Pop two, compare, push boolean result

    OP_JUMP,           // Jump unconditionally: [OP_JUMP, offset_msb, offset_lsb]
    OP_JUMP_IF_FALSE,  // Jump if stack top is false: [OP_JUMP_IF_FALSE, offset_msb, offset_lsb]
    OP_LOOP,           // Loop back unconditionally: [OP_LOOP, offset_msb, offset_lsb]

    OP_CALL,           // Invoke function closure: [OP_CALL, arg_count]
    OP_RETURN,         // Exit call frame and bubble top of stack as result
    OP_PRINT,          // Pop top of stack and print value to stdout
    OP_ARRAY,          // Construct array from stack elements: [OP_ARRAY, count_msb, count_lsb]
    OP_INDEX           // Array indexing subscript
};

} // namespace Nova

#endif // NOVA_VM_OPCODE_HPP
