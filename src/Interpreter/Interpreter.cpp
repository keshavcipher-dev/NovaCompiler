// ============================================================================
// Nova Compiler — Interpreter Implementation
// ============================================================================

#include <Nova/Interpreter/Interpreter.hpp>
#include <Nova/AST/AST.hpp>

#include <iostream>
#include <stdexcept>

namespace Nova {

// ============================================================================
// EnvGuard RAII Scope Guard
// ============================================================================
// A C++ RAII class that automatically swaps the active environment pointer
// and restores it when exiting the C++ function scope.
// This guarantees environment restoration even if a ReturnException is thrown
// during block execution, preventing memory leaks and scope pointer corruptions.
// ============================================================================
struct EnvGuard {
    std::shared_ptr<Environment>& activeEnv;
    std::shared_ptr<Environment> previousEnv;

    EnvGuard(std::shared_ptr<Environment>& active, std::shared_ptr<Environment> next)
        : activeEnv(active), previousEnv(active) {
        activeEnv = next;
    }

    ~EnvGuard() {
        activeEnv = previousEnv;
    }
};

// ============================================================================
// Constructor
// ============================================================================
Interpreter::Interpreter()
    : globals_(std::make_shared<Environment>())
    , environment_(globals_)
    , currentValue_() {}

// ============================================================================
// interpret — Main execution entry
// ============================================================================
void Interpreter::interpret(const std::vector<std::unique_ptr<Stmt>>& statements) {
    for (const auto& stmt : statements) {
        if (stmt) {
            try {
                stmt->accept(*this);
            } catch (const std::exception& e) {
                std::cerr << "runtime error at " << stmt->getLocation().line 
                          << ":" << stmt->getLocation().column << ": " << e.what() << "\n";
                return; // Stop execution on error
            }
        }
    }
}

// ============================================================================
// Helpers
// ============================================================================

Value Interpreter::evaluate(const Expr& expr) {
    expr.accept(*this);
    return currentValue_;
}

void Interpreter::executeBlock(const std::vector<std::unique_ptr<Stmt>>& statements,
                               std::shared_ptr<Environment> env) {
    // Automatically restores active environment when EnvGuard destructor executes.
    EnvGuard guard(environment_, std::move(env));

    for (const auto& stmt : statements) {
        if (stmt) {
            stmt->accept(*this);
        }
    }
}

// ============================================================================
// Expression Evaluation (ASTVisitor overrides)
// ============================================================================

void Interpreter::visitLiteralExpr(const LiteralExpr& expr) {
    // Simply copy literal values directly
    std::visit([this](auto&& val) {
        currentValue_ = Value(val);
    }, expr.getValue());
}

void Interpreter::visitVariableExpr(const VariableExpr& expr) {
    currentValue_ = environment_->get(expr.getName());
}

void Interpreter::visitBinaryExpr(const BinaryExpr& expr) {
    Value left = evaluate(expr.getLeft());
    Value right = evaluate(expr.getRight());
    const std::string& op = expr.getOp();

    // -- String Concatenation (+) --
    if (op == "+" && (left.isString() || right.isString() || left.isChar() || right.isChar())) {
        currentValue_ = Value(left.toString() + right.toString());
        return;
    }

    // -- Modulo (%) --
    if (op == "%") {
        currentValue_ = Value(std::get<int>(left.val) % std::get<int>(right.val));
        return;
    }

    // -- Arithmetic Operations: +, -, *, / --
    if ((op == "+" || op == "-" || op == "*" || op == "/") && left.isNumeric() && right.isNumeric()) {
        if (left.isFloat() || right.isFloat()) {
            double l = left.asDouble();
            double r = right.asDouble();
            if (op == "+") currentValue_ = Value(l + r);
            else if (op == "-") currentValue_ = Value(l - r);
            else if (op == "*") currentValue_ = Value(l * r);
            else if (op == "/") {
                if (r == 0.0) throw std::runtime_error("division by zero");
                currentValue_ = Value(l / r);
            }
        } else {
            int l = std::get<int>(left.val);
            int r = std::get<int>(right.val);
            if (op == "+") currentValue_ = Value(l + r);
            else if (op == "-") currentValue_ = Value(l - r);
            else if (op == "*") currentValue_ = Value(l * r);
            else if (op == "/") {
                if (r == 0) throw std::runtime_error("division by zero");
                currentValue_ = Value(l / r);
            }
        }
        return;
    }

    // -- Comparison Operations: ==, !=, <, >, <=, >= --
    if (op == "==") {
        if (left.isNumeric() && right.isNumeric()) {
            currentValue_ = Value(left.asDouble() == right.asDouble());
        } else {
            currentValue_ = Value(left.val == right.val);
        }
        return;
    }
    if (op == "!=") {
        if (left.isNumeric() && right.isNumeric()) {
            currentValue_ = Value(left.asDouble() != right.asDouble());
        } else {
            currentValue_ = Value(left.val != right.val);
        }
        return;
    }

    if (left.isNumeric() && right.isNumeric()) {
        double l = left.asDouble();
        double r = right.asDouble();
        if (op == "<") currentValue_ = Value(l < r);
        else if (op == ">") currentValue_ = Value(l > r);
        else if (op == "<=") currentValue_ = Value(l <= r);
        else if (op == ">=") currentValue_ = Value(l >= r);
        return;
    }

    // -- Logical Operations: &&, || --
    if (op == "&&") {
        currentValue_ = Value(std::get<bool>(left.val) && std::get<bool>(right.val));
        return;
    }
    if (op == "||") {
        currentValue_ = Value(std::get<bool>(left.val) || std::get<bool>(right.val));
        return;
    }

    currentValue_ = Value(); // Void fallback
}

void Interpreter::visitUnaryExpr(const UnaryExpr& expr) {
    Value right = evaluate(expr.getRight());
    const std::string& op = expr.getOp();

    if (op == "-") {
        if (right.isFloat()) {
            currentValue_ = Value(-std::get<double>(right.val));
        } else {
            currentValue_ = Value(-std::get<int>(right.val));
        }
        return;
    }

    if (op == "!") {
        currentValue_ = Value(!std::get<bool>(right.val));
        return;
    }

    currentValue_ = Value();
}

void Interpreter::visitAssignmentExpr(const AssignmentExpr& expr) {
    Value val = evaluate(expr.getValue());
    environment_->assign(expr.getName(), val);
    currentValue_ = val;
}

// visitCallExpr — bubble execution inside closures
void Interpreter::visitCallExpr(const CallExpr& expr) {
    Value calleeVal = evaluate(expr.getCallee());
    auto closure = std::get<std::shared_ptr<FunctionValue>>(calleeVal.val);
    const FuncStmt* decl = closure->getDeclaration();

    // Evaluate function arguments
    std::vector<Value> argValues;
    for (const auto& arg : expr.getArguments()) {
        argValues.push_back(evaluate(*arg));
    }

    // Build call environment frame based on closure's definition scope context (lexical scoping)
    auto callEnv = std::make_shared<Environment>(closure->getClosure());
    for (std::size_t i = 0; i < decl->getParams().size(); ++i) {
        callEnv->define(decl->getParams()[i], std::move(argValues[i]));
    }

    // Execute body block catching ReturnException to bubble values out cleanly
    Value returnValue;
    try {
        executeBlock(decl->getBody().getStatements(), callEnv);
    } catch (const ReturnException& ret) {
        returnValue = ret.value;
    }

    currentValue_ = std::move(returnValue);
}

void Interpreter::visitArrayExpr(const ArrayExpr& expr) {
    std::vector<Value> elements;
    for (const auto& elem : expr.getElements()) {
        elements.push_back(evaluate(*elem));
    }
    currentValue_ = Value(std::move(elements));
}

void Interpreter::visitIndexExpr(const IndexExpr& expr) {
    Value arrayVal = evaluate(expr.getArray());
    Value indexVal = evaluate(expr.getIndex());

    const auto& elements = std::get<std::vector<Value>>(arrayVal.val);
    int index = std::get<int>(indexVal.val);

    // Enforce array index safety limits at runtime
    if (index < 0 || index >= static_cast<int>(elements.size())) {
        throw std::out_of_range("array index out of bounds: index was " +
                                std::to_string(index) + ", array size is " +
                                std::to_string(elements.size()));
    }

    currentValue_ = elements[index];
}

// ============================================================================
// Statement Execution (ASTVisitor overrides)
// ============================================================================

void Interpreter::visitLetStmt(const LetStmt& stmt) {
    Value initializerValue;
    if (stmt.getInitializer()) {
        initializerValue = evaluate(*stmt.getInitializer());
    }
    environment_->define(stmt.getName(), std::move(initializerValue));
}

void Interpreter::visitBlockStmt(const BlockStmt& stmt) {
    auto blockEnv = std::make_shared<Environment>(environment_);
    executeBlock(stmt.getStatements(), blockEnv);
}

void Interpreter::visitIfStmt(const IfStmt& stmt) {
    Value cond = evaluate(stmt.getCondition());
    if (std::get<bool>(cond.val)) {
        stmt.getThenBranch().accept(*this);
    } else if (stmt.getElseBranch()) {
        stmt.getElseBranch()->accept(*this);
    }
}

void Interpreter::visitWhileStmt(const WhileStmt& stmt) {
    while (true) {
        Value cond = evaluate(stmt.getCondition());
        if (!std::get<bool>(cond.val)) {
            break;
        }
        stmt.getBody().accept(*this);
    }
}

void Interpreter::visitForStmt(const ForStmt& stmt) {
    // Create scope for initializer variables
    auto forEnv = std::make_shared<Environment>(environment_);
    EnvGuard guard(environment_, forEnv);

    if (stmt.getInitializer()) {
        stmt.getInitializer()->accept(*this);
    }

    while (true) {
        if (stmt.getCondition()) {
            Value cond = evaluate(*stmt.getCondition());
            if (!std::get<bool>(cond.val)) {
                break;
            }
        }

        stmt.getBody().accept(*this);

        if (stmt.getIncrement()) {
            (void)evaluate(*stmt.getIncrement());
        }
    }
}

void Interpreter::visitFuncStmt(const FuncStmt& stmt) {
    // Construct closure capturing current active lexical scope environment_
    auto closure = std::make_shared<FunctionValue>(&stmt, environment_);
    environment_->define(stmt.getName(), Value(std::move(closure)));
}

void Interpreter::visitReturnStmt(const ReturnStmt& stmt) {
    Value retVal;
    if (stmt.getValue()) {
        retVal = evaluate(*stmt.getValue());
    }
    throw ReturnException{std::move(retVal)};
}

void Interpreter::visitPrintStmt(const PrintStmt& stmt) {
    Value val = evaluate(stmt.getExpression());
    std::cout << val.toString() << "\n";
}

void Interpreter::visitExpressionStmt(const ExpressionStmt& stmt) {
    (void)evaluate(stmt.getExpression());
}

} // namespace Nova
