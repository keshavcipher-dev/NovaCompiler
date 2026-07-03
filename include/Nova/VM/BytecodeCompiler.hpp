// ============================================================================
// Nova Compiler — Bytecode Compiler Header
// ============================================================================
// Translates parsed AST statements and expressions into stack-based VM bytecode
// operations. Resolves variable indices and jumps offsets.
// ============================================================================

#ifndef NOVA_VM_BYTECODE_COMPILER_HPP
#define NOVA_VM_BYTECODE_COMPILER_HPP

#include <Nova/AST/AST.hpp>
#include <Nova/VM/Chunk.hpp>
#include <Nova/VM/OpCode.hpp>

#include <vector>
#include <string>
#include <memory>

namespace Nova {

class BytecodeCompiler : public ASTVisitor {
public:
    BytecodeCompiler();

    /// Compile parsed AST statements into a runnable bytecode Chunk.
    Chunk compile(const std::vector<std::unique_ptr<Stmt>>& statements);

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
    struct Local {
        std::string name;
        int depth;
    };

    enum class FunctionType {
        TYPE_SCRIPT,
        TYPE_FUNCTION
    };

    /// Nested compilation context for script scope and function definitions.
    struct CompilerContext {
        CompilerContext* enclosing = nullptr;
        Chunk chunk;
        FunctionType type;
        std::vector<Local> locals;
        int scopeDepth = 0;
        std::string name;
    };

    // -- Bytecode Emission Helpers --
    void emitByte(uint8_t byte);
    void emitBytes(uint8_t byte1, uint8_t byte2);
    void emitOp(OpCode op);
    void emitOpByte(OpCode op, uint8_t byte);
    void emitConstant(Value value);

    // -- Jump & Loop Helpers --
    int emitJump(OpCode op);
    void patchJump(int offset);
    void emitLoop(int loopStart);

    // -- Variable Scoping Helpers --
    void beginScope();
    void endScope();
    void addLocal(const std::string& name);
    int resolveLocal(const std::string& name);

    // -- Compiler State --
    CompilerContext* current_ = nullptr;
    int currentLine_ = 1;
};

} // namespace Nova

#endif // NOVA_VM_BYTECODE_COMPILER_HPP
