// ============================================================================
// Nova Compiler — Symbol Table
// ============================================================================
// Manages variable and function symbols within a scope chain.
// Allows nested scopes and symbol lookup with parent propagation.
// ============================================================================

#ifndef NOVA_SEMANTIC_SYMBOL_TABLE_HPP
#define NOVA_SEMANTIC_SYMBOL_TABLE_HPP

#include <Nova/Semantic/Type.hpp>
#include <Nova/Utils/SourceLocation.hpp>

#include <string>
#include <unordered_map>
#include <memory>
#include <optional>

namespace Nova {

/// Represents a declared identifier (variable, parameter, or function).
struct Symbol {
    std::string name;
    Type type;
    SourceLocation location;
};

/// Tracks symbols in a hierarchical scope chain.
class SymbolTable {
public:
    /// Create a scope.
    /// @param parent  Pointer to the enclosing parent scope (nullptr for global scope).
    explicit SymbolTable(std::shared_ptr<SymbolTable> parent = nullptr)
        : parent_(std::move(parent)) {}

    /// Insert a new symbol in the current scope.
    /// @return  false if the symbol is already declared in this scope (duplicate).
    bool insert(const std::string& name, Type type, SourceLocation loc) {
        if (table_.find(name) != table_.end()) {
            return false;
        }
        table_[name] = Symbol{name, std::move(type), std::move(loc)};
        return true;
    }

    /// Lookup a symbol recursively up the scope stack.
    /// @return  Pointer to the Symbol if found, nullptr otherwise.
    [[nodiscard]] const Symbol* lookup(const std::string& name) const {
        auto it = table_.find(name);
        if (it != table_.end()) {
            return &it->second;
        }
        if (parent_) {
            return parent_->lookup(name);
        }
        return nullptr;
    }

    /// Lookup a symbol ONLY in the local scope, ignoring parent scopes.
    /// Used to check for duplicate declarations.
    [[nodiscard]] const Symbol* lookupLocal(const std::string& name) const {
        auto it = table_.find(name);
        if (it != table_.end()) {
            return &it->second;
        }
        return nullptr;
    }

    /// Get the parent scope.
    [[nodiscard]] std::shared_ptr<SymbolTable> getParent() const noexcept {
        return parent_;
    }

private:
    std::shared_ptr<SymbolTable> parent_;
    std::unordered_map<std::string, Symbol> table_;
};

} // namespace Nova

#endif // NOVA_SEMANTIC_SYMBOL_TABLE_HPP
