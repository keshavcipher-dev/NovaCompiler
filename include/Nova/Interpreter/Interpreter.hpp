// ============================================================================
// Nova Compiler — Interpreter
// ============================================================================
// Performs AST tree-walking evaluation. Stores runtime variable values in
// environments, handles function bindings, branching, loops, and calls.
// ============================================================================

#ifndef NOVA_INTERPRETER_INTERPRETER_HPP
#define NOVA_INTERPRETER_INTERPRETER_HPP

#include <Nova/AST/AST.hpp>
#include <Nova/Interpreter/Environment.hpp>
#include <Nova/Interpreter/Value.hpp>

#include <memory>
#include <vector>

namespace Nova {

class Interpreter : public ASTVisitor {
public:
    Interpreter();

    /// Execute a sequence of parsed AST statements.
    void interpret(const std::vector<std::unique_ptr<Stmt>>& statements);

    // -- Expression Visits ----------------------------------------------------
    void visitLiteralExpr(const LiteralExpr& expr) override;
    void visitVariableExpr(const VariableExpr& expr) override;
    void visitBinaryExpr(const BinaryExpr& expr) override;
    void visitUnaryExpr(const UnaryExpr& expr) override;
    void visitAssignmentExpr(const AssignmentExpr& expr) override;
    void visitCallExpr(const CallExpr& expr) override;
    void visitArrayExpr(const ArrayExpr& expr) override;
    void visitIndexExpr(const IndexExpr& expr) override;

    // -- Statement Visits ----------------------------------------------------
    void visitLetStmt(const LetStmt& stmt) override;
    void visitBlockStmt(const BlockStmt& stmt) override;
    void visitIfStmt(const IfStmt& stmt) override;
    void visitWhileStmt(const WhileStmt& stmt) override;
    void visitForStmt(const ForStmt& stmt) override;
    void visitFuncStmt(const FuncStmt& stmt) override;
    void visitReturnStmt(const ReturnStmt& stmt) override;
    void visitPrintStmt(const PrintStmt& stmt) override;
    void visitExpressionStmt(const ExpressionStmt& stmt) override;

private:
    // -- Exception for Return Statement Unwinding ----------------------------
    struct ReturnException {
        Value value;
    };

    /// Evaluate an expression and return its runtime Value.
    Value evaluate(const Expr& expr);

    /// Execute a list of statements in the context of a specific environment.
    void executeBlock(const std::vector<std::unique_ptr<Stmt>>& statements,
                      std::shared_ptr<Environment> env);

    // -- State ----------------------------------------------------------------
    std::shared_ptr<Environment> globals_;          ///< The root global scope
    std::shared_ptr<Environment> environment_;      ///< The active lexical scope
    Value currentValue_;                            ///< Accumulator for expression evaluations
};

} // namespace Nova

#endif // NOVA_INTERPRETER_INTERPRETER_HPP
