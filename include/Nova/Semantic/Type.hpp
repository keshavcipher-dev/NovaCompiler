// ============================================================================
// Nova Compiler — Type Representation
// ============================================================================
// Defines the TypeKind enum and the Type class, which represents the type
// signatures of variables, arrays, literals, and functions in Nova.
// ============================================================================

#ifndef NOVA_SEMANTIC_TYPE_HPP
#define NOVA_SEMANTIC_TYPE_HPP

#include <string>
#include <vector>
#include <memory>
#include <algorithm>

namespace Nova {

/// Basic kinds of types in the Nova language.
enum class TypeKind {
    Int,
    Float,
    String,
    Bool,
    Char,
    Array,
    Function,
    Void,
    Error   ///< Placeholder to prevent cascading errors on malformed syntax
};

class Type {
public:
    // -- Static Factory Builders ----------------------------------------------
    
    static Type makeInt()      { return Type(TypeKind::Int); }
    static Type makeFloat()    { return Type(TypeKind::Float); }
    static Type makeString()   { return Type(TypeKind::String); }
    static Type makeBool()     { return Type(TypeKind::Bool); }
    static Type makeChar()     { return Type(TypeKind::Char); }
    static Type makeVoid()     { return Type(TypeKind::Void); }
    static Type makeError()    { return Type(TypeKind::Error); }
    
    static Type makeArray(Type elementType) {
        Type t(TypeKind::Array);
        t.elementType_ = std::make_shared<Type>(std::move(elementType));
        return t;
    }
    
    static Type makeFunction(std::vector<Type> paramTypes, Type returnType) {
        Type t(TypeKind::Function);
        t.paramTypes_ = std::move(paramTypes);
        t.returnType_ = std::make_shared<Type>(std::move(returnType));
        return t;
    }

    // -- Constructor ----------------------------------------------------------
    explicit Type(TypeKind kind) : kind_(kind) {}
    Type() : kind_(TypeKind::Error) {} // Default constructor to Error

    // -- Accessors ------------------------------------------------------------
    [[nodiscard]] TypeKind getKind() const noexcept { return kind_; }
    
    [[nodiscard]] const Type& getElementType() const {
        return *elementType_;
    }
    
    [[nodiscard]] const std::vector<Type>& getParamTypes() const noexcept {
        return paramTypes_;
    }
    
    [[nodiscard]] const Type& getReturnType() const {
        return *returnType_;
    }

    // -- Type Utility Checks ---------------------------------------------------
    [[nodiscard]] bool isInt()      const noexcept { return kind_ == TypeKind::Int; }
    [[nodiscard]] bool isFloat()    const noexcept { return kind_ == TypeKind::Float; }
    [[nodiscard]] bool isNumeric()  const noexcept { return kind_ == TypeKind::Int || kind_ == TypeKind::Float; }
    [[nodiscard]] bool isString()   const noexcept { return kind_ == TypeKind::String; }
    [[nodiscard]] bool isBool()     const noexcept { return kind_ == TypeKind::Bool; }
    [[nodiscard]] bool isChar()     const noexcept { return kind_ == TypeKind::Char; }
    [[nodiscard]] bool isVoid()     const noexcept { return kind_ == TypeKind::Void; }
    [[nodiscard]] bool isArray()    const noexcept { return kind_ == TypeKind::Array; }
    [[nodiscard]] bool isFunction() const noexcept { return kind_ == TypeKind::Function; }
    [[nodiscard]] bool isError()    const noexcept { return kind_ == TypeKind::Error; }

    // -- Compatibility & Equivalence -----------------------------------------
    
    /// Checks if this type is exactly equal to another type (strict matching).
    bool operator==(const Type& other) const {
        if (kind_ != other.kind_) return false;
        
        if (kind_ == TypeKind::Array) {
            return *elementType_ == *other.elementType_;
        }
        
        if (kind_ == TypeKind::Function) {
            if (*returnType_ != *other.returnType_) return false;
            if (paramTypes_.size() != other.paramTypes_.size()) return false;
            for (std::size_t i = 0; i < paramTypes_.size(); ++i) {
                if (paramTypes_[i] != other.paramTypes_[i]) return false;
            }
            return true;
        }
        
        return true;
    }

    bool operator!=(const Type& other) const {
        return !(*this == other);
    }

    /// Checks if a value of 'other' type can be safely assigned or promoted
    /// to 'this' type (e.g. promoting Int to Float).
    [[nodiscard]] bool isCompatibleWith(const Type& other) const {
        // If either is Error, suppress further diagnostics by claiming compatibility
        if (isError() || other.isError()) return true;
        
        // Exact matches are always compatible
        if (*this == other) return true;
        
        // Implicit promotion: Int can promote to Float
        if (isFloat() && other.isInt()) return true;
        
        return false;
    }

    // -- Visual Representation ------------------------------------------------
    [[nodiscard]] std::string toString() const {
        switch (kind_) {
            case TypeKind::Int:      return "int";
            case TypeKind::Float:    return "float";
            case TypeKind::String:   return "string";
            case TypeKind::Bool:     return "bool";
            case TypeKind::Char:     return "char";
            case TypeKind::Void:     return "void";
            case TypeKind::Error:    return "error";
            case TypeKind::Array:
                return "array[" + elementType_->toString() + "]";
            case TypeKind::Function: {
                std::string s = "func(";
                for (std::size_t i = 0; i < paramTypes_.size(); ++i) {
                    if (i > 0) s += ", ";
                    s += paramTypes_[i].toString();
                }
                s += ") -> " + returnType_->toString();
                return s;
            }
        }
        return "unknown";
    }

private:
    TypeKind kind_;
    std::shared_ptr<Type> elementType_;        ///< Elements (if array)
    std::vector<Type> paramTypes_;             ///< Params (if function)
    std::shared_ptr<Type> returnType_;         ///< Return (if function)
};

} // namespace Nova

#endif // NOVA_SEMANTIC_TYPE_HPP
