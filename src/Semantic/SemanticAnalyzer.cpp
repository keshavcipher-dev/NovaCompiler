// ============================================================================
// Nova Compiler — Semantic Analyzer Implementation
// ============================================================================

#include <Nova/Semantic/SemanticAnalyzer.hpp>
#include <Nova/Utils/ErrorReporter.hpp>

#include <iostream>

namespace Nova {

// ============================================================================
// Constructor
// ============================================================================
SemanticAnalyzer::SemanticAnalyzer(ErrorReporter& reporter)
    : reporter_(reporter)
    , currentScope_(std::make_shared<SymbolTable>())
    , currentType_(Type::makeError()) {}

// ============================================================================
// analyze — Main entry point
// ============================================================================
void SemanticAnalyzer::analyze(const std::vector<std::unique_ptr<Stmt>>& statements) {
    for (const auto& stmt : statements) {
        if (stmt) {
            stmt->accept(*this);
        }
    }
}

// ============================================================================
// Helper Operations
// ============================================================================

void enterScope() noexcept; // Helper declarations

void SemanticAnalyzer::enterScope() noexcept {
    currentScope_ = std::make_shared<SymbolTable>(currentScope_);
}

void SemanticAnalyzer::exitScope() noexcept {
    if (currentScope_->getParent()) {
        currentScope_ = currentScope_->getParent();
    }
}

Type SemanticAnalyzer::checkExpression(const Expr& expr) {
    expr.accept(*this);
    return currentType_;
}

// ============================================================================
// Expression Type Checking (ASTVisitor overrides)
// ============================================================================

// visitLiteralExpr — literal leaves
void SemanticAnalyzer::visitLiteralExpr(const LiteralExpr& expr) {
    std::visit([this](auto&& val) {
        using T = std::decay_t<decltype(val)>;
        if constexpr (std::is_same_v<T, int>) {
            currentType_ = Type::makeInt();
        } else if constexpr (std::is_same_v<T, double>) {
            currentType_ = Type::makeFloat();
        } else if constexpr (std::is_same_v<T, std::string>) {
            currentType_ = Type::makeString();
        } else if constexpr (std::is_same_v<T, char>) {
            currentType_ = Type::makeChar();
        } else if constexpr (std::is_same_v<T, bool>) {
            currentType_ = Type::makeBool();
        } else {
            currentType_ = Type::makeError();
        }
    }, expr.getValue());
}

// visitVariableExpr — variable read lookup
void SemanticAnalyzer::visitVariableExpr(const VariableExpr& expr) {
    const Symbol* sym = currentScope_->lookup(expr.getName());
    if (!sym) {
        reporter_.reportError(expr.getLocation(), "undefined variable '" + expr.getName() + "'", expr.getName().length());
        currentType_ = Type::makeError();
        return;
    }
    currentType_ = sym->type;
}

// visitBinaryExpr — arithmetic, comparison, logical checks
void SemanticAnalyzer::visitBinaryExpr(const BinaryExpr& expr) {
    Type leftType = checkExpression(expr.getLeft());
    Type rightType = checkExpression(expr.getRight());
    const std::string& op = expr.getOp();

    // If either side is already an error, propagate the error silently to prevent cascade warnings
    if (leftType.isError() || rightType.isError()) {
        currentType_ = Type::makeError();
        return;
    }

    // -- Arithmetic Operators: +, -, *, /, % --
    if (op == "+" || op == "-" || op == "*" || op == "/" || op == "%") {
        // String/Char concatenation for '+'
        if (op == "+" && (leftType.isString() || rightType.isString())) {
            if (leftType.isString() || leftType.isChar()) {
                if (rightType.isString() || rightType.isChar()) {
                    currentType_ = Type::makeString();
                    return;
                }
            }
            reporter_.reportError(expr.getLocation(), "cannot concatenate '" + leftType.toString() + "' and '" + rightType.toString() + "'");
            currentType_ = Type::makeError();
            return;
        }

        // Modulo % requires both operands to be strictly integers
        if (op == "%") {
            if (leftType.isInt() && rightType.isInt()) {
                currentType_ = Type::makeInt();
                return;
            }
            reporter_.reportError(expr.getLocation(), "modulo operator '%' requires integer operands, got '" + leftType.toString() + "' and '" + rightType.toString() + "'");
            currentType_ = Type::makeError();
            return;
        }

        // General arithmetic require numeric operands (Int, Float)
        if (leftType.isNumeric() && rightType.isNumeric()) {
            // Implicit promotion: if either operand is float, result is float.
            if (leftType.isFloat() || rightType.isFloat()) {
                currentType_ = Type::makeFloat();
            } else {
                currentType_ = Type::makeInt();
            }
            return;
        }

        reporter_.reportError(expr.getLocation(), "operator '" + op + "' is not supported for types '" + leftType.toString() + "' and '" + rightType.toString() + "'");
        currentType_ = Type::makeError();
        return;
    }

    // -- Comparison Operators: ==, !=, <, >, <=, >= --
    if (op == "==" || op == "!=" || op == "<" || op == ">" || op == "<=" || op == ">=") {
        if (op == "==" || op == "!=") {
            // Equality check: must be compatible types
            if (leftType.isCompatibleWith(rightType) || rightType.isCompatibleWith(leftType)) {
                currentType_ = Type::makeBool();
                return;
            }
            reporter_.reportError(expr.getLocation(), "cannot compare equality of different types '" + leftType.toString() + "' and '" + rightType.toString() + "'");
            currentType_ = Type::makeError();
            return;
        }

        // Ordering operators (<, >, <=, >=) require numeric operands
        if (leftType.isNumeric() && rightType.isNumeric()) {
            currentType_ = Type::makeBool();
            return;
        }

        reporter_.reportError(expr.getLocation(), "ordering operator '" + op + "' requires numeric operands, got '" + leftType.toString() + "' and '" + rightType.toString() + "'");
        currentType_ = Type::makeError();
        return;
    }

    // -- Logical Operators: &&, || --
    if (op == "&&" || op == "||") {
        if (leftType.isBool() && rightType.isBool()) {
            currentType_ = Type::makeBool();
            return;
        }
        reporter_.reportError(expr.getLocation(), "logical operator '" + op + "' requires boolean operands, got '" + leftType.toString() + "' and '" + rightType.toString() + "'");
        currentType_ = Type::makeError();
        return;
    }

    currentType_ = Type::makeError();
}

// visitUnaryExpr — unary checks (-x, !x)
void SemanticAnalyzer::visitUnaryExpr(const UnaryExpr& expr) {
    Type rightType = checkExpression(expr.getRight());
    const std::string& op = expr.getOp();

    if (rightType.isError()) {
        currentType_ = Type::makeError();
        return;
    }

    if (op == "-") {
        if (rightType.isNumeric()) {
            currentType_ = rightType;
            return;
        }
        reporter_.reportError(expr.getLocation(), "negation operator '-' requires a numeric operand, got '" + rightType.toString() + "'");
        currentType_ = Type::makeError();
        return;
    }

    if (op == "!") {
        if (rightType.isBool()) {
            currentType_ = Type::makeBool();
            return;
        }
        reporter_.reportError(expr.getLocation(), "logical negation operator '!' requires a boolean operand, got '" + rightType.toString() + "'");
        currentType_ = Type::makeError();
        return;
    }

    currentType_ = Type::makeError();
}

// visitAssignmentExpr — variable updates
void SemanticAnalyzer::visitAssignmentExpr(const AssignmentExpr& expr) {
    const Symbol* sym = currentScope_->lookup(expr.getName());
    if (!sym) {
        reporter_.reportError(expr.getLocation(), "undefined variable '" + expr.getName() + "'", expr.getName().length());
        currentType_ = Type::makeError();
        return;
    }

    Type valueType = checkExpression(expr.getValue());
    if (valueType.isError()) {
        currentType_ = sym->type;
        return;
    }

    if (!sym->type.isCompatibleWith(valueType)) {
        reporter_.reportError(expr.getLocation(), "cannot assign value of type '" + valueType.toString() + "' to variable '" + expr.getName() + "' of type '" + sym->type.toString() + "'");
    }

    currentType_ = sym->type;
}

// visitCallExpr — function call argument matching
void SemanticAnalyzer::visitCallExpr(const CallExpr& expr) {
    Type calleeType = checkExpression(expr.getCallee());
    if (calleeType.isError()) {
        currentType_ = Type::makeError();
        return;
    }

    if (!calleeType.isFunction()) {
        reporter_.reportError(expr.getLocation(), "expression is not callable");
        currentType_ = Type::makeError();
        return;
    }

    const auto& expectedParams = calleeType.getParamTypes();
    const auto& args = expr.getArguments();

    if (args.size() != expectedParams.size()) {
        reporter_.reportError(expr.getLocation(), "function call expected " + std::to_string(expectedParams.size()) + " argument(s), got " + std::to_string(args.size()));
        currentType_ = calleeType.getReturnType();
        return;
    }

    for (std::size_t i = 0; i < args.size(); ++i) {
        Type argType = checkExpression(*args[i]);
        if (!expectedParams[i].isCompatibleWith(argType)) {
            reporter_.reportError(args[i]->getLocation(), "argument type mismatch: expected '" + expectedParams[i].toString() + "', got '" + argType.toString() + "'");
        }
    }

    currentType_ = calleeType.getReturnType();
}

// visitArrayExpr — array elements compatibility
void SemanticAnalyzer::visitArrayExpr(const ArrayExpr& expr) {
    const auto& elements = expr.getElements();
    if (elements.empty()) {
        // Empty arrays default to array[int] for convenience, or can resolve dynamically.
        currentType_ = Type::makeArray(Type::makeInt());
        return;
    }

    Type firstType = checkExpression(*elements[0]);
    if (firstType.isError()) {
        currentType_ = Type::makeError();
        return;
    }

    // Determine a common compatible type for the array elements
    Type commonType = firstType;
    for (std::size_t i = 1; i < elements.size(); ++i) {
        Type elemType = checkExpression(*elements[i]);
        if (elemType.isError()) continue;

        if (commonType.isCompatibleWith(elemType)) {
            // commonType remains (e.g. Float is compatible with Int)
        } else if (elemType.isCompatibleWith(commonType)) {
            // Promote commonType to elemType (e.g. Int is promoted to Float)
            commonType = elemType;
        } else {
            reporter_.reportError(elements[i]->getLocation(), "array elements must have compatible types. Element at index " + std::to_string(i) + " is '" + elemType.toString() + "', which conflicts with preceding elements of type '" + commonType.toString() + "'");
            currentType_ = Type::makeError();
            return;
        }
    }

    currentType_ = Type::makeArray(commonType);
}

// visitIndexExpr — subscript array reads: arr[index]
void SemanticAnalyzer::visitIndexExpr(const IndexExpr& expr) {
    Type arrayType = checkExpression(expr.getArray());
    Type indexType = checkExpression(expr.getIndex());

    if (arrayType.isError() || indexType.isError()) {
        currentType_ = Type::makeError();
        return;
    }

    if (!arrayType.isArray()) {
        reporter_.reportError(expr.getArray().getLocation(), "subscript operator '[]' is only supported on arrays, got '" + arrayType.toString() + "'");
        currentType_ = Type::makeError();
        return;
    }

    if (!indexType.isInt()) {
        reporter_.reportError(expr.getIndex().getLocation(), "array index must be an integer, got '" + indexType.toString() + "'");
    }

    currentType_ = arrayType.getElementType();
}

// ============================================================================
// Statement Validation (ASTVisitor overrides)
// ============================================================================

// visitLetStmt — declare new local variables
void SemanticAnalyzer::visitLetStmt(const LetStmt& stmt) {
    Type initType = Type::makeInt(); // Default
    if (stmt.getInitializer()) {
        initType = checkExpression(*stmt.getInitializer());
    }

    if (initType.isError()) return;

    // Check duplicate declaration in the local scope block.
    // Shadowing outer variables is allowed.
    if (currentScope_->lookupLocal(stmt.getName())) {
        reporter_.reportError(stmt.getLocation(), "redefinition of variable '" + stmt.getName() + "' in the same scope", stmt.getName().length());
        return;
    }

    currentScope_->insert(stmt.getName(), initType, stmt.getLocation());
}

// visitBlockStmt — scopes creation
void SemanticAnalyzer::visitBlockStmt(const BlockStmt& stmt) {
    enterScope();
    for (const auto& subStmt : stmt.getStatements()) {
        if (subStmt) {
            subStmt->accept(*this);
        }
    }
    exitScope();
}

// visitIfStmt — branch blocks verification
void SemanticAnalyzer::visitIfStmt(const IfStmt& stmt) {
    Type condType = checkExpression(stmt.getCondition());
    if (!condType.isError() && !condType.isBool()) {
        reporter_.reportError(stmt.getCondition().getLocation(), "if condition must evaluate to a boolean, got '" + condType.toString() + "'");
    }

    stmt.getThenBranch().accept(*this);
    if (stmt.getElseBranch()) {
        stmt.getElseBranch()->accept(*this);
    }
}

// visitWhileStmt — loop blocks verification
void SemanticAnalyzer::visitWhileStmt(const WhileStmt& stmt) {
    Type condType = checkExpression(stmt.getCondition());
    if (!condType.isError() && !condType.isBool()) {
        reporter_.reportError(stmt.getCondition().getLocation(), "while condition must evaluate to a boolean, got '" + condType.toString() + "'");
    }

    stmt.getBody().accept(*this);
}

// visitForStmt — loop context scopes
void SemanticAnalyzer::visitForStmt(const ForStmt& stmt) {
    // The loop variable declared in the initializer exists in its own outer scope
    enterScope();

    if (stmt.getInitializer()) {
        stmt.getInitializer()->accept(*this);
    }

    if (stmt.getCondition()) {
        Type condType = checkExpression(*stmt.getCondition());
        if (!condType.isError() && !condType.isBool()) {
            reporter_.reportError(stmt.getCondition()->getLocation(), "for condition must evaluate to a boolean, got '" + condType.toString() + "'");
        }
    }

    if (stmt.getIncrement()) {
        (void)checkExpression(*stmt.getIncrement());
    }

    stmt.getBody().accept(*this);

    exitScope();
}

// visitFuncStmt — function definitions and return type propagation
// Since there are no parameter type annotations, we default parameters to type 'Int'.
// We infer the return type dynamically based on return statements inside the body.
void SemanticAnalyzer::visitFuncStmt(const FuncStmt& stmt) {
    // Check if the function name itself is a duplicate in the current scope.
    if (currentScope_->lookupLocal(stmt.getName())) {
        reporter_.reportError(stmt.getLocation(), "redefinition of function '" + stmt.getName() + "' in the same scope", stmt.getName().length());
        return;
    }

    // Default parameter signatures to Int
    std::vector<Type> paramTypes(stmt.getParams().size(), Type::makeInt());

    // Register a temporary function signature returning Int so that recursive calls work
    // and resolve to a valid callable name during the body analysis.
    Type tempFuncType = Type::makeFunction(paramTypes, Type::makeInt());
    currentScope_->insert(stmt.getName(), tempFuncType, stmt.getLocation());

    // Enclose function body execution within its local scope frame
    enterScope();
    
    // Add parameter symbols inside the function scope block
    for (std::size_t i = 0; i < stmt.getParams().size(); ++i) {
        currentScope_->insert(stmt.getParams()[i], paramTypes[i], stmt.getLocation());
    }

    // Set expectation tracking for return type resolution
    std::optional<Type> outerReturnType = expectedReturnType_;
    bool outerInsideFunction = insideFunction_;

    expectedReturnType_ = std::nullopt; // Reset return type tracker (to be populated by first return)
    insideFunction_ = true;             // We are now inside a function scope

    // Analyze body block
    for (const auto& subStmt : stmt.getBody().getStatements()) {
        if (subStmt) {
            subStmt->accept(*this);
        }
    }

    // Deduce return type from returns or fall back to void
    Type resolvedReturnType = Type::makeVoid();
    if (expectedReturnType_.has_value()) {
        resolvedReturnType = expectedReturnType_.value();
    }

    // Restore surrounding function return context (if any)
    expectedReturnType_ = outerReturnType;
    insideFunction_ = outerInsideFunction;
    
    exitScope();

    // Re-register the correct inferred function type in the parent scope
    const Symbol* sym = currentScope_->lookupLocal(stmt.getName());
    if (sym) {
        // cast const away to update it directly in place. This avoids table removals.
        const_cast<Symbol*>(sym)->type = Type::makeFunction(paramTypes, resolvedReturnType);
    }
}

// visitReturnStmt — return validation
void SemanticAnalyzer::visitReturnStmt(const ReturnStmt& stmt) {
    // Check if we are at the global level
    if (!insideFunction_) {
        reporter_.reportError(stmt.getLocation(), "return statement is only allowed inside functions");
        return;
    }

    Type exprType = Type::makeVoid();
    if (stmt.getValue()) {
        exprType = checkExpression(*stmt.getValue());
    }

    if (exprType.isError()) return;

    if (!expectedReturnType_.has_value()) {
        // First return statement sets the expected return type
        expectedReturnType_ = exprType;
    } else {
        // Enforce subsequent returns match the type of the first return statement
        Type currentExpected = expectedReturnType_.value();
        if (!currentExpected.isCompatibleWith(exprType)) {
            reporter_.reportError(stmt.getLocation(), "mismatched return types: expected '" + currentExpected.toString() + "', got '" + exprType.toString() + "'");
        }
    }
}

// visitPrintStmt — print checking
void SemanticAnalyzer::visitPrintStmt(const PrintStmt& stmt) {
    Type exprType = checkExpression(stmt.getExpression());
    if (exprType.isVoid()) {
        reporter_.reportError(stmt.getLocation(), "cannot print void expression");
    }
}

// visitExpressionStmt — standalone expressions check
void SemanticAnalyzer::visitExpressionStmt(const ExpressionStmt& stmt) {
    (void)checkExpression(stmt.getExpression());
}

} // namespace Nova
