// ============================================================================
// Nova Compiler — Runtime Value Representation
// ============================================================================
// Defines the Value class and the FunctionValue class, representing
// dynamically typed runtime objects and closures during interpretation.
// ============================================================================

#ifndef NOVA_INTERPRETER_VALUE_HPP
#define NOVA_INTERPRETER_VALUE_HPP

#include <string>
#include <vector>
#include <memory>
#include <variant>

namespace Nova {

// Forward declarations
class Environment;
class FuncStmt;
struct Value;

/// Represents a user-defined function closure at runtime.
class FunctionValue {
public:
    FunctionValue(const FuncStmt* declaration, std::shared_ptr<Environment> closure)
        : declaration_(declaration), closure_(std::move(closure)) {}

    [[nodiscard]] const FuncStmt* getDeclaration() const noexcept { return declaration_; }
    [[nodiscard]] std::shared_ptr<Environment> getClosure() const noexcept { return closure_; }

private:
    const FuncStmt* declaration_;
    std::shared_ptr<Environment> closure_;
};

class Chunk;

/// Represents a compiled function containing VM bytecode.
class BytecodeFunction {
public:
    BytecodeFunction(std::string name, int arity, std::shared_ptr<Chunk> chunk)
        : name_(std::move(name)), arity_(arity), chunk_(std::move(chunk)) {}

    [[nodiscard]] const std::string& getName() const { return name_; }
    [[nodiscard]] int getArity() const { return arity_; }
    [[nodiscard]] std::shared_ptr<Chunk> getChunk() const { return chunk_; }

private:
    std::string name_;
    int arity_;
    std::shared_ptr<Chunk> chunk_;
};

using ValueVariant = std::variant<
    std::monostate,                      // Representing Void / Null
    int,
    double,
    std::string,
    char,
    bool,
    std::vector<Value>,                  // Recursive representation of array elements
    std::shared_ptr<FunctionValue>,      // AST function closures
    std::shared_ptr<BytecodeFunction>    // VM bytecode functions
>;

struct Value {
    ValueVariant val;

    // Constructors
    Value() : val(std::monostate{}) {}
    explicit Value(ValueVariant v) : val(std::move(v)) {}
    
    // Explicit overloaded constructors to guarantee correct variant index resolution
    Value(int i) : val(i) {}
    Value(double d) : val(d) {}
    Value(std::string s) : val(std::move(s)) {}
    Value(const char* s) : val(std::string(s)) {} // Support string literals as std::string
    Value(char c) : val(c) {}
    Value(bool b) : val(b) {}
    Value(std::vector<Value> v) : val(std::move(v)) {}
    Value(std::shared_ptr<FunctionValue> f) : val(std::move(f)) {}
    Value(std::shared_ptr<BytecodeFunction> b) : val(std::move(b)) {}

    // Type query helpers
    [[nodiscard]] bool isVoid()       const noexcept { return std::holds_alternative<std::monostate>(val); }
    [[nodiscard]] bool isInt()        const noexcept { return std::holds_alternative<int>(val); }
    [[nodiscard]] bool isFloat()      const noexcept { return std::holds_alternative<double>(val); }
    [[nodiscard]] bool isNumeric()    const noexcept { return isInt() || isFloat(); }
    [[nodiscard]] bool isString()     const noexcept { return std::holds_alternative<std::string>(val); }
    [[nodiscard]] bool isChar()       const noexcept { return std::holds_alternative<char>(val); }
    [[nodiscard]] bool isBool()       const noexcept { return std::holds_alternative<bool>(val); }
    [[nodiscard]] bool isArray()      const noexcept { return std::holds_alternative<std::vector<Value>>(val); }
    [[nodiscard]] bool isASTFunction() const noexcept { return std::holds_alternative<std::shared_ptr<FunctionValue>>(val); }
    [[nodiscard]] bool isVMFunction()  const noexcept { return std::holds_alternative<std::shared_ptr<BytecodeFunction>>(val); }
    [[nodiscard]] bool isFunction()   const noexcept { return isASTFunction() || isVMFunction(); }

    /// Promotes Int to double where necessary for generic arithmetic.
    [[nodiscard]] double asDouble() const {
        if (isInt()) return static_cast<double>(std::get<int>(val));
        return std::get<double>(val);
    }

    /// Custom operator== to support recursive variant and vector comparisons.
    bool operator==(const Value& other) const {
        if (val.index() != other.val.index()) return false;
        return val == other.val;
    }

    /// visual conversion for printing to console
    [[nodiscard]] std::string toString() const {
        if (isVoid()) return "void";
        if (isInt()) return std::to_string(std::get<int>(val));
        if (isFloat()) return std::to_string(std::get<double>(val));
        if (isString()) return std::get<std::string>(val);
        if (isChar()) return std::string(1, std::get<char>(val));
        if (isBool()) return std::get<bool>(val) ? "true" : "false";
        if (isArray()) {
            std::string s = "[";
            const auto& arr = std::get<std::vector<Value>>(val);
            for (std::size_t i = 0; i < arr.size(); ++i) {
                if (i > 0) s += ", ";
                s += arr[i].toString();
            }
            s += "]";
            return s;
        }
        if (isFunction()) return "<function>";
        return "unknown";
    }
};

} // namespace Nova

#endif // NOVA_INTERPRETER_VALUE_HPP
