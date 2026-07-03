// ============================================================================
// Nova Compiler — Bytecode Chunk Container
// ============================================================================
// Stores compiled bytecode instructions, line numbers for debugging, and a
// constant pool for caching literals and function closures.
// ============================================================================

#ifndef NOVA_VM_CHUNK_HPP
#define NOVA_VM_CHUNK_HPP

#include <Nova/Interpreter/Value.hpp>

#include <vector>
#include <cstdint>
#include <cstddef>

namespace Nova {

class Chunk {
public:
    Chunk() = default;

    /// Write a byte (instruction or operand) to this chunk.
    /// @param byte  The value to append.
    /// @param line  The source file line number for debugging.
    void write(uint8_t byte, int line) {
        code_.push_back(byte);
        lines_.push_back(line);
    }

    /// Add a value to the constant pool and return its index.
    /// @param value  The literal or function symbol value.
    /// @return The constant pool slot index.
    std::size_t addConstant(Value value) {
        constants_.push_back(std::move(value));
        return constants_.size() - 1;
    }

    // Accessors
    [[nodiscard]] const std::vector<uint8_t>& getCode() const noexcept { return code_; }
    [[nodiscard]] std::vector<uint8_t>& getCode() noexcept { return code_; }
    [[nodiscard]] const std::vector<Value>& getConstants() const noexcept { return constants_; }
    [[nodiscard]] const std::vector<int>& getLines() const noexcept { return lines_; }

    [[nodiscard]] int getLine(std::size_t offset) const noexcept {
        if (offset >= lines_.size()) return -1;
        return lines_[offset];
    }

private:
    std::vector<uint8_t> code_;
    std::vector<Value> constants_;
    std::vector<int> lines_;
};

} // namespace Nova

#endif // NOVA_VM_CHUNK_HPP
