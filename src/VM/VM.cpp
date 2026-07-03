// ============================================================================
// Nova Compiler — Virtual Machine Implementation
// ============================================================================

#include <Nova/VM/VM.hpp>
#include <Nova/VM/OpCode.hpp>
#include <Nova/VM/Chunk.hpp>

#include <iostream>
#include <iomanip>
#include <stdexcept>

// Uncomment to trace bytecode execution step-by-step in console
// #define DEBUG_TRACE_EXECUTION

namespace Nova {

namespace {
bool isFalsey(const Value& value) {
    if (value.isVoid()) return true;
    if (value.isBool()) return !std::get<bool>(value.val);
    return false;
}
} // anonymous namespace

// ============================================================================
// Constructor
// ============================================================================
VM::VM() {
    stack_.reserve(256);
}

// ============================================================================
// Stack Operations
// ============================================================================

void VM::push(Value value) {
    stack_.push_back(std::move(value));
}

Value VM::pop() {
    if (stack_.empty()) {
        throw std::runtime_error("VM stack underflow: popped empty stack.");
    }
    Value val = std::move(stack_.back());
    stack_.pop_back();
    return val;
}

const Value& VM::peek(int distance) const {
    if (stack_.size() <= static_cast<std::size_t>(distance)) {
        throw std::runtime_error("VM stack bounds error during peek().");
    }
    return stack_[stack_.size() - 1 - distance];
}

// ============================================================================
// interpret — Main VM execute interface
// ============================================================================
InterpretResult VM::interpret(const Chunk& chunk) {
    // Setup initial script top-level frame closure
    auto scriptFunc = std::make_shared<BytecodeFunction>(
        "script",
        0,
        std::make_shared<Chunk>(chunk)
    );

    CallFrame frame;
    frame.function = scriptFunc;
    frame.ip = scriptFunc->getChunk()->getCode().data();
    frame.slots = 0;

    frames_.clear();
    frames_.push_back(frame);
    
    stack_.clear();
    // Reserve slot 0 on stack (for function representation alignment)
    push(Value(scriptFunc));

    return run();
}

// ============================================================================
// run — Execution dispatch loop
// ============================================================================
InterpretResult VM::run() {
    CallFrame* frame = &frames_.back();

    // Helpers macro definitions
    #define READ_BYTE() (*frame->ip++)
    
    #define READ_SHORT() \
        (frame->ip += 2, (uint16_t)((frame->ip[-2] << 8) | frame->ip[-1]))
        
    #define READ_CONSTANT() \
        (frame->function->getChunk()->getConstants()[READ_BYTE()])

    while (true) {
        #ifdef DEBUG_TRACE_EXECUTION
        // Print active stack layout
        std::cout << "          ";
        for (const auto& val : stack_) {
            std::cout << "[ " << val.toString() << " ]";
        }
        std::cout << "\n";
        
        // Print instruction details
        std::size_t offset = frame->ip - frame->function->getChunk()->getCode().data();
        disassembleInstruction(*frame->function->getChunk(), offset);
        #endif

        uint8_t instruction = READ_BYTE();
        switch (static_cast<OpCode>(instruction)) {
            case OpCode::OP_CONSTANT: {
                push(READ_CONSTANT());
                break;
            }
            case OpCode::OP_VOID: {
                push(Value());
                break;
            }
            case OpCode::OP_TRUE: {
                push(Value(true));
                break;
            }
            case OpCode::OP_FALSE: {
                push(Value(false));
                break;
            }
            case OpCode::OP_POP: {
                pop();
                break;
            }
            case OpCode::OP_GET_LOCAL: {
                uint8_t slot = READ_BYTE();
                push(stack_[frame->slots + slot]);
                break;
            }
            case OpCode::OP_SET_LOCAL: {
                uint8_t slot = READ_BYTE();
                stack_[frame->slots + slot] = peek(0);
                break;
            }
            case OpCode::OP_DEFINE_GLOBAL: {
                std::string name = std::get<std::string>(READ_CONSTANT().val);
                globals_[name] = pop();
                break;
            }
            case OpCode::OP_GET_GLOBAL: {
                std::string name = std::get<std::string>(READ_CONSTANT().val);
                auto it = globals_.find(name);
                if (it == globals_.end()) {
                    runtimeError("Undefined variable '" + name + "'.");
                    return InterpretResult::INTERPRET_RUNTIME_ERROR;
                }
                push(it->second);
                break;
            }
            case OpCode::OP_SET_GLOBAL: {
                std::string name = std::get<std::string>(READ_CONSTANT().val);
                auto it = globals_.find(name);
                if (it == globals_.end()) {
                    runtimeError("Undefined variable '" + name + "'.");
                    return InterpretResult::INTERPRET_RUNTIME_ERROR;
                }
                it->second = peek(0);
                break;
            }
            case OpCode::OP_ADD: {
                Value r = pop();
                Value l = pop();
                if (l.isString() || r.isString() || l.isChar() || r.isChar()) {
                    push(Value(l.toString() + r.toString()));
                } else if (l.isFloat() || r.isFloat()) {
                    push(Value(l.asDouble() + r.asDouble()));
                } else {
                    push(Value(std::get<int>(l.val) + std::get<int>(r.val)));
                }
                break;
            }
            case OpCode::OP_SUBTRACT: {
                Value r = pop();
                Value l = pop();
                if (l.isFloat() || r.isFloat()) push(Value(l.asDouble() - r.asDouble()));
                else push(Value(std::get<int>(l.val) - std::get<int>(r.val)));
                break;
            }
            case OpCode::OP_MULTIPLY: {
                Value r = pop();
                Value l = pop();
                if (l.isFloat() || r.isFloat()) push(Value(l.asDouble() * r.asDouble()));
                else push(Value(std::get<int>(l.val) * std::get<int>(r.val)));
                break;
            }
            case OpCode::OP_DIVIDE: {
                Value r = pop();
                Value l = pop();
                double divisor = r.asDouble();
                if (divisor == 0.0) {
                    runtimeError("division by zero");
                    return InterpretResult::INTERPRET_RUNTIME_ERROR;
                }
                if (l.isFloat() || r.isFloat()) {
                    push(Value(l.asDouble() / divisor));
                } else {
                    push(Value(std::get<int>(l.val) / std::get<int>(r.val)));
                }
                break;
            }
            case OpCode::OP_MODULO: {
                Value r = pop();
                Value l = pop();
                int divisor = std::get<int>(r.val);
                if (divisor == 0) {
                    runtimeError("division by zero");
                    return InterpretResult::INTERPRET_RUNTIME_ERROR;
                }
                push(Value(std::get<int>(l.val) % divisor));
                break;
            }
            case OpCode::OP_NEGATE: {
                Value val = pop();
                if (val.isFloat()) push(Value(-std::get<double>(val.val)));
                else push(Value(-std::get<int>(val.val)));
                break;
            }
            case OpCode::OP_NOT: {
                push(Value(!std::get<bool>(pop().val)));
                break;
            }
            case OpCode::OP_EQUAL: {
                Value r = pop();
                Value l = pop();
                if (l.isNumeric() && r.isNumeric()) {
                    push(Value(l.asDouble() == r.asDouble()));
                } else {
                    push(Value(l.val == r.val));
                }
                break;
            }
            case OpCode::OP_NOT_EQUAL: {
                Value r = pop();
                Value l = pop();
                if (l.isNumeric() && r.isNumeric()) {
                    push(Value(l.asDouble() != r.asDouble()));
                } else {
                    push(Value(l.val != r.val));
                }
                break;
            }
            case OpCode::OP_GREATER: {
                Value r = pop();
                Value l = pop();
                push(Value(l.asDouble() > r.asDouble()));
                break;
            }
            case OpCode::OP_GREATER_EQUAL: {
                Value r = pop();
                Value l = pop();
                push(Value(l.asDouble() >= r.asDouble()));
                break;
            }
            case OpCode::OP_LESS: {
                Value r = pop();
                Value l = pop();
                push(Value(l.asDouble() < r.asDouble()));
                break;
            }
            case OpCode::OP_LESS_EQUAL: {
                Value r = pop();
                Value l = pop();
                push(Value(l.asDouble() <= r.asDouble()));
                break;
            }
            case OpCode::OP_JUMP: {
                uint16_t offset = READ_SHORT();
                frame->ip += offset;
                break;
            }
            case OpCode::OP_JUMP_IF_FALSE: {
                uint16_t offset = READ_SHORT();
                if (isFalsey(peek(0))) {
                    frame->ip += offset;
                }
                break;
            }
            case OpCode::OP_LOOP: {
                uint16_t offset = READ_SHORT();
                frame->ip -= offset;
                break;
            }
            case OpCode::OP_CALL: {
                uint8_t argCount = READ_BYTE();
                Value calleeVal = peek(argCount);
                if (!calleeVal.isVMFunction()) {
                    runtimeError("Expression is not callable.");
                    return InterpretResult::INTERPRET_RUNTIME_ERROR;
                }

                auto closure = std::get<std::shared_ptr<BytecodeFunction>>(calleeVal.val);
                if (closure->getArity() != argCount) {
                    runtimeError("Function call expected " + std::to_string(closure->getArity()) +
                                 " argument(s), got " + std::to_string(argCount) + ".");
                    return InterpretResult::INTERPRET_RUNTIME_ERROR;
                }

                if (frames_.size() >= 256) {
                    runtimeError("Stack overflow: Call depth limit exceeded.");
                    return InterpretResult::INTERPRET_RUNTIME_ERROR;
                }

                // Push new execution call frame
                CallFrame nextFrame;
                nextFrame.function = closure;
                nextFrame.ip = closure->getChunk()->getCode().data();
                nextFrame.slots = stack_.size() - argCount - 1;

                frames_.push_back(nextFrame);
                frame = &frames_.back(); // Update active frame pointer
                break;
            }
            case OpCode::OP_RETURN: {
                Value result = pop();
                std::size_t slotsOffset = frame->slots;

                // Exit active execution frame
                frames_.pop_back();
                
                // If it was the top-level script returning, execute exit complete
                if (frames_.empty()) {
                    return InterpretResult::INTERPRET_OK;
                }

                // Clean stack slots (removes function closure reference and parameter slots)
                stack_.resize(slotsOffset);
                push(std::move(result)); // push return result

                frame = &frames_.back(); // Restore caller frame context
                break;
            }
            case OpCode::OP_PRINT: {
                std::cout << pop().toString() << "\n";
                break;
            }
            case OpCode::OP_ARRAY: {
                uint16_t count = READ_SHORT();
                std::vector<Value> elements(count);
                // Stack elements are pushed left-to-right, so we extract in reverse order
                for (int i = static_cast<int>(count) - 1; i >= 0; --i) {
                    elements[i] = pop();
                }
                push(Value(std::move(elements)));
                break;
            }
            case OpCode::OP_INDEX: {
                Value indexVal = pop();
                Value arrayVal = pop();

                const auto& elements = std::get<std::vector<Value>>(arrayVal.val);
                int index = std::get<int>(indexVal.val);

                if (index < 0 || index >= static_cast<int>(elements.size())) {
                    runtimeError("array index out of bounds: index was " +
                                 std::to_string(index) + ", array size is " +
                                 std::to_string(elements.size()));
                    return InterpretResult::INTERPRET_RUNTIME_ERROR;
                }

                push(elements[index]);
                break;
            }
            default: {
                runtimeError("Unknown OpCode instruction '" + std::to_string(instruction) + "'.");
                return InterpretResult::INTERPRET_RUNTIME_ERROR;
            }
        }
    }

    #undef READ_BYTE
    #undef READ_SHORT
    #undef READ_CONSTANT
}

// ============================================================================
// runtimeError — Print runtime trace diagnostics
// ============================================================================
void VM::runtimeError(const std::string& message) {
    std::cerr << "runtime error: " << message << "\n";
    // Print stack trace frames
    for (int i = static_cast<int>(frames_.size()) - 1; i >= 0; --i) {
        const auto& frame = frames_[i];
        std::size_t offset = frame.ip - frame.function->getChunk()->getCode().data() - 1;
        int line = frame.function->getChunk()->getLine(offset);
        std::cerr << "  [line " << line << "] in " << frame.function->getName() << "()\n";
    }
}

// ============================================================================
// disassembleInstruction — Helper disassembler trace execution
// ============================================================================
std::size_t VM::disassembleInstruction(const Chunk& chunk, std::size_t offset) {
    std::cout << std::setfill('0') << std::setw(4) << offset << " ";
    
    // Print line mapping
    if (offset > 0 && chunk.getLine(offset) == chunk.getLine(offset - 1)) {
        std::cout << "   | ";
    } else {
        std::cout << std::setfill(' ') << std::setw(4) << chunk.getLine(offset) << " ";
    }

    uint8_t instruction = chunk.getCode()[offset];
    
    #define SIMPLE_INSTRUCTION(name) \
        std::cout << name << "\n";   \
        return offset + 1;

    #define BYTE_INSTRUCTION(name) \
        std::cout << std::left << std::setw(16) << name << " " << (int)chunk.getCode()[offset + 1] << "\n"; \
        return offset + 2;

    #define JUMP_INSTRUCTION(name) \
        { \
            uint16_t val = (uint16_t)((chunk.getCode()[offset + 1] << 8) | chunk.getCode()[offset + 2]); \
            std::cout << std::left << std::setw(16) << name << " " << (int)val << "\n"; \
            return offset + 3; \
        }

    switch (static_cast<OpCode>(instruction)) {
        case OpCode::OP_CONSTANT: {
            uint8_t constantIdx = chunk.getCode()[offset + 1];
            std::cout << std::left << std::setw(16) << "OP_CONSTANT" << " " << (int)constantIdx << " '";
            std::cout << chunk.getConstants()[constantIdx].toString() << "'\n";
            return offset + 2;
        }
        case OpCode::OP_VOID: SIMPLE_INSTRUCTION("OP_VOID")
        case OpCode::OP_TRUE: SIMPLE_INSTRUCTION("OP_TRUE")
        case OpCode::OP_FALSE: SIMPLE_INSTRUCTION("OP_FALSE")
        case OpCode::OP_POP: SIMPLE_INSTRUCTION("OP_POP")
        case OpCode::OP_GET_LOCAL: BYTE_INSTRUCTION("OP_GET_LOCAL")
        case OpCode::OP_SET_LOCAL: BYTE_INSTRUCTION("OP_SET_LOCAL")
        case OpCode::OP_DEFINE_GLOBAL: {
            uint8_t constantIdx = chunk.getCode()[offset + 1];
            std::cout << std::left << std::setw(16) << "OP_DEFINE_GLOBAL" << " " << (int)constantIdx << " '";
            std::cout << chunk.getConstants()[constantIdx].toString() << "'\n";
            return offset + 2;
        }
        case OpCode::OP_GET_GLOBAL: {
            uint8_t constantIdx = chunk.getCode()[offset + 1];
            std::cout << std::left << std::setw(16) << "OP_GET_GLOBAL" << " " << (int)constantIdx << " '";
            std::cout << chunk.getConstants()[constantIdx].toString() << "'\n";
            return offset + 2;
        }
        case OpCode::OP_SET_GLOBAL: {
            uint8_t constantIdx = chunk.getCode()[offset + 1];
            std::cout << std::left << std::setw(16) << "OP_SET_GLOBAL" << " " << (int)constantIdx << " '";
            std::cout << chunk.getConstants()[constantIdx].toString() << "'\n";
            return offset + 2;
        }
        case OpCode::OP_ADD: SIMPLE_INSTRUCTION("OP_ADD")
        case OpCode::OP_SUBTRACT: SIMPLE_INSTRUCTION("OP_SUBTRACT")
        case OpCode::OP_MULTIPLY: SIMPLE_INSTRUCTION("OP_MULTIPLY")
        case OpCode::OP_DIVIDE: SIMPLE_INSTRUCTION("OP_DIVIDE")
        case OpCode::OP_MODULO: SIMPLE_INSTRUCTION("OP_MODULO")
        case OpCode::OP_NEGATE: SIMPLE_INSTRUCTION("OP_NEGATE")
        case OpCode::OP_NOT: SIMPLE_INSTRUCTION("OP_NOT")
        case OpCode::OP_EQUAL: SIMPLE_INSTRUCTION("OP_EQUAL")
        case OpCode::OP_NOT_EQUAL: SIMPLE_INSTRUCTION("OP_NOT_EQUAL")
        case OpCode::OP_GREATER: SIMPLE_INSTRUCTION("OP_GREATER")
        case OpCode::OP_GREATER_EQUAL: SIMPLE_INSTRUCTION("OP_GREATER_EQUAL")
        case OpCode::OP_LESS: SIMPLE_INSTRUCTION("OP_LESS")
        case OpCode::OP_LESS_EQUAL: SIMPLE_INSTRUCTION("OP_LESS_EQUAL")
        case OpCode::OP_JUMP: JUMP_INSTRUCTION("OP_JUMP")
        case OpCode::OP_JUMP_IF_FALSE: JUMP_INSTRUCTION("OP_JUMP_IF_FALSE")
        case OpCode::OP_LOOP: JUMP_INSTRUCTION("OP_LOOP")
        case OpCode::OP_CALL: BYTE_INSTRUCTION("OP_CALL")
        case OpCode::OP_RETURN: SIMPLE_INSTRUCTION("OP_RETURN")
        case OpCode::OP_PRINT: SIMPLE_INSTRUCTION("OP_PRINT")
        case OpCode::OP_ARRAY: JUMP_INSTRUCTION("OP_ARRAY")
        case OpCode::OP_INDEX: SIMPLE_INSTRUCTION("OP_INDEX")
        default:
            std::cout << "Unknown instruction " << (int)instruction << "\n";
            return offset + 1;
    }

    #undef SIMPLE_INSTRUCTION
    #undef BYTE_INSTRUCTION
    #undef JUMP_INSTRUCTION
}

} // namespace Nova
