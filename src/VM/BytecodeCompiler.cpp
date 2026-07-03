// ============================================================================
// Nova Compiler — Bytecode Compiler Implementation
// ============================================================================

#include <Nova/VM/BytecodeCompiler.hpp>
#include <Nova/VM/Chunk.hpp>
#include <Nova/VM/OpCode.hpp>

#include <stdexcept>
#include <iostream>

namespace Nova {

// ============================================================================
// Constructor
// ============================================================================
BytecodeCompiler::BytecodeCompiler() : current_(nullptr), currentLine_(1) {}

// ============================================================================
// compile — Main compile entry
// ============================================================================
Chunk BytecodeCompiler::compile(const std::vector<std::unique_ptr<Stmt>>& statements) {
    CompilerContext scriptContext;
    scriptContext.type = FunctionType::TYPE_SCRIPT;
    scriptContext.scopeDepth = 0;
    
    // Switch to script compilation context
    current_ = &scriptContext;
    
    // Reserve slot 0 for function/script self-representation alignment
    addLocal("");

    for (const auto& stmt : statements) {
        if (stmt) {
            currentLine_ = stmt->getLocation().line;
            stmt->accept(*this);
        }
    }

    // Default top-level return value is Void
    emitOp(OpCode::OP_VOID);
    emitOp(OpCode::OP_RETURN);

    return std::move(scriptContext.chunk);
}

// ============================================================================
// Bytecode Emission Helpers
// ============================================================================

void BytecodeCompiler::emitByte(uint8_t byte) {
    current_->chunk.write(byte, currentLine_);
}

void BytecodeCompiler::emitBytes(uint8_t byte1, uint8_t byte2) {
    emitByte(byte1);
    emitByte(byte2);
}

void BytecodeCompiler::emitOp(OpCode op) {
    emitByte(static_cast<uint8_t>(op));
}

void BytecodeCompiler::emitOpByte(OpCode op, uint8_t byte) {
    emitOp(op);
    emitByte(byte);
}

void BytecodeCompiler::emitConstant(Value value) {
    std::size_t idx = current_->chunk.addConstant(std::move(value));
    if (idx > 255) {
        throw std::runtime_error("Compile error: Constant pool limit (256) exceeded in bytecode chunk.");
    }
    emitOpByte(OpCode::OP_CONSTANT, static_cast<uint8_t>(idx));
}

// ============================================================================
// Control Flow Backpatching Helpers
// ============================================================================

int BytecodeCompiler::emitJump(OpCode op) {
    emitOp(op);
    // Write 2 dummy bytes for offset placeholder
    emitByte(0xff);
    emitByte(0xff);
    return static_cast<int>(current_->chunk.getCode().size()) - 2;
}

void BytecodeCompiler::patchJump(int offset) {
    // Determine how many bytes we are jumping over
    int jump = static_cast<int>(current_->chunk.getCode().size()) - offset - 2;
    if (jump > 65535) {
        throw std::runtime_error("Compile error: Branch jump offset limit (65535 bytes) exceeded.");
    }
    current_->chunk.getCode()[offset] = (jump >> 8) & 0xff;
    current_->chunk.getCode()[offset + 1] = jump & 0xff;
}

void BytecodeCompiler::emitLoop(int loopStart) {
    emitOp(OpCode::OP_LOOP);
    // Determine loop offset (+ 2 bytes to jump over loop offset itself)
    int offset = static_cast<int>(current_->chunk.getCode().size()) - loopStart + 2;
    if (offset > 65535) {
        throw std::runtime_error("Compile error: Loop jump offset limit (65535 bytes) exceeded.");
    }
    emitByte((offset >> 8) & 0xff);
    emitByte(offset & 0xff);
}

// ============================================================================
// Scoping & Local Slot Resolution Helpers
// ============================================================================

void BytecodeCompiler::beginScope() {
    current_->scopeDepth++;
}

void BytecodeCompiler::endScope() {
    current_->scopeDepth--;
    // Pop all local variables that were defined inside this scope depth
    while (!current_->locals.empty() && current_->locals.back().depth > current_->scopeDepth) {
        emitOp(OpCode::OP_POP);
        current_->locals.pop_back();
    }
}

void BytecodeCompiler::addLocal(const std::string& name) {
    Local local{name, current_->scopeDepth};
    current_->locals.push_back(local);
}

int BytecodeCompiler::resolveLocal(const std::string& name) {
    // Scan backward to resolve variable shadowed slots correctly
    for (int i = static_cast<int>(current_->locals.size()) - 1; i >= 0; --i) {
        if (current_->locals[i].name == name) {
            return i;
        }
    }
    return -1;
}

// ============================================================================
// Expression Compilations (ASTVisitor overrides)
// ============================================================================

void BytecodeCompiler::visitLiteralExpr(const LiteralExpr& expr) {
    std::visit([this](auto&& val) {
        using T = std::decay_t<decltype(val)>;
        if constexpr (std::is_same_v<T, bool>) {
            emitOp(val ? OpCode::OP_TRUE : OpCode::OP_FALSE);
        } else {
            emitConstant(Value(val));
        }
    }, expr.getValue());
}

void BytecodeCompiler::visitVariableExpr(const VariableExpr& expr) {
    int slot = resolveLocal(expr.getName());
    if (slot != -1) {
        emitOpByte(OpCode::OP_GET_LOCAL, static_cast<uint8_t>(slot));
    } else {
        std::size_t nameIdx = current_->chunk.addConstant(Value(expr.getName()));
        emitOpByte(OpCode::OP_GET_GLOBAL, static_cast<uint8_t>(nameIdx));
    }
}

void BytecodeCompiler::visitBinaryExpr(const BinaryExpr& expr) {
    const std::string& op = expr.getOp();

    // -- Logical short-circuiting AND (&&) --
    if (op == "&&") {
        expr.getLeft().accept(*this);
        int endJump = emitJump(OpCode::OP_JUMP_IF_FALSE);
        emitOp(OpCode::OP_POP); // Pop left value if true
        expr.getRight().accept(*this);
        patchJump(endJump);
        return;
    }

    // -- Logical short-circuiting OR (||) --
    if (op == "||") {
        expr.getLeft().accept(*this);
        int elseJump = emitJump(OpCode::OP_JUMP_IF_FALSE);
        int endJump = emitJump(OpCode::OP_JUMP);
        patchJump(elseJump);
        emitOp(OpCode::OP_POP); // Pop left value if false
        expr.getRight().accept(*this);
        patchJump(endJump);
        return;
    }

    // General left/right compilation for arithmetic and comparisons
    expr.getLeft().accept(*this);
    expr.getRight().accept(*this);

    if (op == "+") emitOp(OpCode::OP_ADD);
    else if (op == "-") emitOp(OpCode::OP_SUBTRACT);
    else if (op == "*") emitOp(OpCode::OP_MULTIPLY);
    else if (op == "/") emitOp(OpCode::OP_DIVIDE);
    else if (op == "%") emitOp(OpCode::OP_MODULO);
    else if (op == "==") emitOp(OpCode::OP_EQUAL);
    else if (op == "!=") emitOp(OpCode::OP_NOT_EQUAL);
    else if (op == ">") emitOp(OpCode::OP_GREATER);
    else if (op == ">=") emitOp(OpCode::OP_GREATER_EQUAL);
    else if (op == "<") emitOp(OpCode::OP_LESS);
    else if (op == "<=") emitOp(OpCode::OP_LESS_EQUAL);
}

void BytecodeCompiler::visitUnaryExpr(const UnaryExpr& expr) {
    expr.getRight().accept(*this);
    const std::string& op = expr.getOp();
    
    if (op == "-") emitOp(OpCode::OP_NEGATE);
    else if (op == "!") emitOp(OpCode::OP_NOT);
}

void BytecodeCompiler::visitAssignmentExpr(const AssignmentExpr& expr) {
    expr.getValue().accept(*this);
    int slot = resolveLocal(expr.getName());
    if (slot != -1) {
        emitOpByte(OpCode::OP_SET_LOCAL, static_cast<uint8_t>(slot));
    } else {
        std::size_t nameIdx = current_->chunk.addConstant(Value(expr.getName()));
        emitOpByte(OpCode::OP_SET_GLOBAL, static_cast<uint8_t>(nameIdx));
    }
}

void BytecodeCompiler::visitCallExpr(const CallExpr& expr) {
    // Evaluate callee first (pushes function closure onto stack)
    expr.getCallee().accept(*this);
    
    // Evaluate argument values onto stack left-to-right
    for (const auto& arg : expr.getArguments()) {
        arg->accept(*this);
    }

    emitOpByte(OpCode::OP_CALL, static_cast<uint8_t>(expr.getArguments().size()));
}

void BytecodeCompiler::visitArrayExpr(const ArrayExpr& expr) {
    for (const auto& elem : expr.getElements()) {
        elem->accept(*this);
    }
    std::size_t count = expr.getElements().size();
    emitOp(OpCode::OP_ARRAY);
    emitByte((count >> 8) & 0xff);
    emitByte(count & 0xff);
}

void BytecodeCompiler::visitIndexExpr(const IndexExpr& expr) {
    expr.getArray().accept(*this);
    expr.getIndex().accept(*this);
    emitOp(OpCode::OP_INDEX);
}

// ============================================================================
// Statement Compilations (ASTVisitor overrides)
// ============================================================================

void BytecodeCompiler::visitLetStmt(const LetStmt& stmt) {
    if (stmt.getInitializer()) {
        stmt.getInitializer()->accept(*this);
    } else {
        emitOp(OpCode::OP_VOID);
    }

    if (current_->scopeDepth > 0) {
        // Local variables live on the stack. Just declare slot binding.
        addLocal(stmt.getName());
    } else {
        // Define global variable mapping
        std::size_t idx = current_->chunk.addConstant(Value(stmt.getName()));
        emitOpByte(OpCode::OP_DEFINE_GLOBAL, static_cast<uint8_t>(idx));
    }
}

void BytecodeCompiler::visitBlockStmt(const BlockStmt& stmt) {
    beginScope();
    for (const auto& blockStmt : stmt.getStatements()) {
        if (blockStmt) blockStmt->accept(*this);
    }
    endScope();
}

void BytecodeCompiler::visitIfStmt(const IfStmt& stmt) {
    stmt.getCondition().accept(*this);
    int thenJump = emitJump(OpCode::OP_JUMP_IF_FALSE);
    emitOp(OpCode::OP_POP); // Pop true condition value

    stmt.getThenBranch().accept(*this);

    if (stmt.getElseBranch()) {
        int elseJump = emitJump(OpCode::OP_JUMP);
        patchJump(thenJump);
        emitOp(OpCode::OP_POP); // Pop false condition value
        
        stmt.getElseBranch()->accept(*this);
        patchJump(elseJump);
    } else {
        int endJump = emitJump(OpCode::OP_JUMP);
        patchJump(thenJump);
        emitOp(OpCode::OP_POP); // Pop false condition value
        patchJump(endJump);
    }
}

void BytecodeCompiler::visitWhileStmt(const WhileStmt& stmt) {
    int loopStart = static_cast<int>(current_->chunk.getCode().size());
    stmt.getCondition().accept(*this);
    
    int exitJump = emitJump(OpCode::OP_JUMP_IF_FALSE);
    emitOp(OpCode::OP_POP); // Pop true condition

    stmt.getBody().accept(*this);

    emitLoop(loopStart);
    patchJump(exitJump);
    emitOp(OpCode::OP_POP); // Pop false condition
}

void BytecodeCompiler::visitForStmt(const ForStmt& stmt) {
    beginScope();
    
    if (stmt.getInitializer()) {
        stmt.getInitializer()->accept(*this);
    }

    int loopStart = static_cast<int>(current_->chunk.getCode().size());
    int exitJump = -1;

    if (stmt.getCondition()) {
        stmt.getCondition()->accept(*this);
        exitJump = emitJump(OpCode::OP_JUMP_IF_FALSE);
        emitOp(OpCode::OP_POP); // Pop condition
    }

    stmt.getBody().accept(*this);

    if (stmt.getIncrement()) {
        stmt.getIncrement()->accept(*this);
        emitOp(OpCode::OP_POP); // Discard increment result from stack top
    }

    emitLoop(loopStart);

    if (exitJump != -1) {
        patchJump(exitJump);
        emitOp(OpCode::OP_POP); // Pop false condition
    }

    endScope();
}

void BytecodeCompiler::visitFuncStmt(const FuncStmt& stmt) {
    CompilerContext funcContext;
    funcContext.enclosing = current_;
    funcContext.type = FunctionType::TYPE_FUNCTION;
    funcContext.name = stmt.getName();
    funcContext.scopeDepth = 0;

    // Switch context
    current_ = &funcContext;
    beginScope();

    // Reserve slot 0 for function closure self-representation on call stack
    addLocal("");

    // Parameter variables mapping on function slots stack frame
    for (const auto& param : stmt.getParams()) {
        addLocal(param);
    }

    // Compile body block statements
    for (const auto& s : stmt.getBody().getStatements()) {
        if (s) s->accept(*this);
    }

    // Force default void return if block doesn't terminate with OP_RETURN
    if (funcContext.chunk.getCode().empty() ||
        static_cast<OpCode>(funcContext.chunk.getCode().back()) != OpCode::OP_RETURN) {
        emitOp(OpCode::OP_VOID);
        emitOp(OpCode::OP_RETURN);
    }

    endScope();
    
    // Switch context back to enclosing parent scope
    current_ = funcContext.enclosing;

    // Create VM function closure representation
    auto bytecodeFunc = std::make_shared<BytecodeFunction>(
        stmt.getName(),
        static_cast<int>(stmt.getParams().size()),
        std::make_shared<Chunk>(std::move(funcContext.chunk))
    );

    // Push function constant onto parent chunk constant pool
    std::size_t constIdx = current_->chunk.addConstant(Value(bytecodeFunc));

    if (current_->scopeDepth > 0) {
        // In local scope, functions act like local slots variable assignments
        emitOpByte(OpCode::OP_CONSTANT, static_cast<uint8_t>(constIdx));
        addLocal(stmt.getName());
    } else {
        // Global scope function definition
        emitOpByte(OpCode::OP_CONSTANT, static_cast<uint8_t>(constIdx));
        std::size_t nameIdx = current_->chunk.addConstant(Value(stmt.getName()));
        emitOpByte(OpCode::OP_DEFINE_GLOBAL, static_cast<uint8_t>(nameIdx));
    }
}

void BytecodeCompiler::visitReturnStmt(const ReturnStmt& stmt) {
    if (stmt.getValue()) {
        stmt.getValue()->accept(*this);
    } else {
        emitOp(OpCode::OP_VOID);
    }
    emitOp(OpCode::OP_RETURN);
}

void BytecodeCompiler::visitPrintStmt(const PrintStmt& stmt) {
    stmt.getExpression().accept(*this);
    emitOp(OpCode::OP_PRINT);
}

void BytecodeCompiler::visitExpressionStmt(const ExpressionStmt& stmt) {
    stmt.getExpression().accept(*this);
    emitOp(OpCode::OP_POP); // Pop expression statement result to clean stack
}

} // namespace Nova
