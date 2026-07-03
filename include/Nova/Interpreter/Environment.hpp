// ============================================================================
// Nova Compiler — Runtime Environment
// ============================================================================
// Tracks variable bindings at runtime. Connects nested blocks together to form
// the dynamic scope chain.
// ============================================================================

#ifndef NOVA_INTERPRETER_ENVIRONMENT_HPP
#define NOVA_INTERPRETER_ENVIRONMENT_HPP

#include <Nova/Interpreter/Value.hpp>

#include <string>
#include <unordered_map>
#include <memory>

namespace Nova {

class Environment : public std::enable_shared_from_this<Environment> {
public:
    /// Create a new runtime environment block.
    /// @param parent  The outer enclosing scope (nullptr for global scope).
    explicit Environment(std::shared_ptr<Environment> parent = nullptr)
        : parent_(std::move(parent)) {}

    /// Define a new variable in the local scope.
    void define(const std::string& name, Value value) {
        values_[name] = std::move(value);
    }

    /// Assign a value to a variable by walking up the scope chain.
    void assign(const std::string& name, Value value) {
        auto it = values_.find(name);
        if (it != values_.end()) {
            it->second = std::move(value);
            return;
        }
        if (parent_) {
            parent_->assign(name, std::move(value));
            return;
        }
    }

    /// Retrieve a variable's value recursively down the scope chain.
    [[nodiscard]] Value get(const std::string& name) const {
        auto it = values_.find(name);
        if (it != values_.end()) {
            return it->second;
        }
        if (parent_) {
            return parent_->get(name);
        }
        return Value(); // Return void value if not found
    }

    /// Access enclosing scope block.
    [[nodiscard]] std::shared_ptr<Environment> getParent() const noexcept {
        return parent_;
    }

private:
    std::shared_ptr<Environment> parent_;
    std::unordered_map<std::string, Value> values_;
};

} // namespace Nova

#endif // NOVA_INTERPRETER_ENVIRONMENT_HPP
