// ============================================================================
// Nova Compiler — Native C Codegen Header
// ============================================================================
// Translates type-checked AST nodes into standard, compilable C99 source code.
// ============================================================================

#ifndef NOVA_CODEGEN_CODEGEN_HPP
#define NOVA_CODEGEN_CODEGEN_HPP

#include <Nova/AST/AST.hpp>

#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

namespace Nova {

class Codegen : public ASTVisitor {
public:
    Codegen() = default;

    /// Compile a list of statements into standard C99 source code.
    std::string generate(const std::vector<std::unique_ptr<Stmt>>& statements);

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
    /// Recursively deduce the C type string of an expression.
    [[nodiscard]] std::string deduceCType(const Expr& expr) const;

    // -- Code Accumulators --
    std::stringstream forwardDecls_;
    std::stringstream functions_;
    std::stringstream code_;
    std::stringstream* activeStream_ = nullptr;
    int scopeDepth_ = 0;

    // -- Code Gen State mappings --
    std::unordered_map<std::string, std::string> varTypes_;
    std::unordered_map<std::string, std::vector<std::string>> funcParamNames_;
};

} // namespace Nova

#endif // NOVA_CODEGEN_CODEGEN_HPP
