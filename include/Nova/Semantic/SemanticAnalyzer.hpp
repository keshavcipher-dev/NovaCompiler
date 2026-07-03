// ============================================================================
// Nova Compiler — Semantic Analyzer
// ============================================================================
// Performs type checking, symbol resolution, scoping rules, parameter limits,
// duplicate variable checks, and return type matching.
// ============================================================================

#ifndef NOVA_SEMANTIC_SEMANTIC_ANALYZER_HPP
#define NOVA_SEMANTIC_SEMANTIC_ANALYZER_HPP

#include <Nova/AST/AST.hpp>
#include <Nova/Semantic/SymbolTable.hpp>
#include <Nova/Semantic/Type.hpp>

#include <memory>
#include <vector>
#include <optional>

namespace Nova {

class ErrorReporter;

class SemanticAnalyzer : public ASTVisitor {
public:
    explicit SemanticAnalyzer(ErrorReporter& reporter);

    /// Run semantic analysis on the complete list of AST statements.
    void analyze(const std::vector<std::unique_ptr<Stmt>>& statements);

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
    // -- Helper Scope Operations ----------------------------------------------
    void enterScope() noexcept;
    void exitScope() noexcept;
    
    /// Resolve the type of an expression node.
    [[nodiscard]] Type checkExpression(const Expr& expr);

    // -- State ----------------------------------------------------------------
    ErrorReporter& reporter_;
    std::shared_ptr<SymbolTable> currentScope_;
    Type currentType_;                               ///< Passes types up the visitor stack
    std::optional<Type> expectedReturnType_;         ///< Return type of current function
    bool insideFunction_ = false;                    ///< Tracks whether we are inside a function block
};

} // namespace Nova

#endif // NOVA_SEMANTIC_SEMANTIC_ANALYZER_HPP
