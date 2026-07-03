// ============================================================================
// Nova Compiler — Abstract Syntax Tree (AST) Nodes
// ============================================================================
// Defines the base AST classes, the Visitor pattern interface, and all
// concrete Statement and Expression nodes.
//
// DESIGN DECISIONS:
// • We use a polymorphic class hierarchy. The root is ASTNode, split into
//   Expr (nodes that evaluate to a value) and Stmt (nodes that perform actions).
// • Ownership of sub-nodes is strictly managed via std::unique_ptr. Since trees
//   have a strict hierarchical ownership model, unique_ptr is the correct choice.
// • Literal values are stored in LiteralExpr using std::variant to achieve
//   type safety without raw casting or heap allocations.
//
// INTERVIEW TALKING POINT:
// "The AST design separates concerns via the Visitor Pattern. ASTNode represents
//  the syntax structure, while operations like printing, semantic analysis,
//  and interpretation are implemented as separate Visitor classes. This conforms
//  to the Open-Closed Principle (OCP) — we can add new operations without
//  modifying the node classes."
// ============================================================================

#ifndef NOVA_AST_AST_HPP
#define NOVA_AST_AST_HPP

#include <Nova/Utils/SourceLocation.hpp>

#include <memory>        // std::unique_ptr, std::make_unique
#include <string>        // std::string
#include <vector>        // std::vector
#include <variant>       // std::variant
#include <ostream>

namespace Nova {

// -- Forward Declarations of Expression Nodes --------------------------------
class LiteralExpr;
class VariableExpr;
class BinaryExpr;
class UnaryExpr;
class AssignmentExpr;
class CallExpr;
class ArrayExpr;
class IndexExpr;

// -- Forward Declarations of Statement Nodes ---------------------------------
class LetStmt;
class BlockStmt;
class IfStmt;
class WhileStmt;
class ForStmt;
class FuncStmt;
class ReturnStmt;
class PrintStmt;
class ExpressionStmt;

// ============================================================================
// ASTVisitor Interface
// ============================================================================
// The interface representing any operation that traverses the AST.
// Implementations of this class define what happens when visiting each node type.
// ============================================================================
class ASTVisitor {
public:
    virtual ~ASTVisitor() = default;

    // Expressions
    virtual void visitLiteralExpr(const LiteralExpr& expr) = 0;
    virtual void visitVariableExpr(const VariableExpr& expr) = 0;
    virtual void visitBinaryExpr(const BinaryExpr& expr) = 0;
    virtual void visitUnaryExpr(const UnaryExpr& expr) = 0;
    virtual void visitAssignmentExpr(const AssignmentExpr& expr) = 0;
    virtual void visitCallExpr(const CallExpr& expr) = 0;
    virtual void visitArrayExpr(const ArrayExpr& expr) = 0;
    virtual void visitIndexExpr(const IndexExpr& expr) = 0;

    // Statements
    virtual void visitLetStmt(const LetStmt& stmt) = 0;
    virtual void visitBlockStmt(const BlockStmt& stmt) = 0;
    virtual void visitIfStmt(const IfStmt& stmt) = 0;
    virtual void visitWhileStmt(const WhileStmt& stmt) = 0;
    virtual void visitForStmt(const ForStmt& stmt) = 0;
    virtual void visitFuncStmt(const FuncStmt& stmt) = 0;
    virtual void visitReturnStmt(const ReturnStmt& stmt) = 0;
    virtual void visitPrintStmt(const PrintStmt& stmt) = 0;
    virtual void visitExpressionStmt(const ExpressionStmt& stmt) = 0;
};

// ============================================================================
// Base ASTNode Class
// ============================================================================
class ASTNode {
public:
    explicit ASTNode(SourceLocation location) : location_(std::move(location)) {}
    virtual ~ASTNode() = default;

    /// Retrieve the location of this node in the source file.
    [[nodiscard]] const SourceLocation& getLocation() const noexcept { return location_; }

    /// Accept method for visitor traversal.
    virtual void accept(ASTVisitor& visitor) const = 0;

private:
    SourceLocation location_;
};

// ============================================================================
// Base Expression Class (Expr)
// ============================================================================
// Expressions evaluate to a value (e.g. arithmetic, variable lookup, calls).
// ============================================================================
class Expr : public ASTNode {
public:
    using ASTNode::ASTNode;
};

// ============================================================================
// Base Statement Class (Stmt)
// ============================================================================
// Statements represent commands that perform actions but do not yield a value.
// ============================================================================
class Stmt : public ASTNode {
public:
    using ASTNode::ASTNode;
};

// ============================================================================
// Concrete Expression Nodes
// ============================================================================

/// Represents a literal value (Integer, Float, String, Character, or Boolean).
class LiteralExpr : public Expr {
public:
    // Type-safe union of all literal value types in Nova.
    using ValueType = std::variant<int, double, std::string, char, bool>;

    LiteralExpr(ValueType value, SourceLocation location)
        : Expr(std::move(location)), value_(std::move(value)) {}

    [[nodiscard]] const ValueType& getValue() const noexcept { return value_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitLiteralExpr(*this); }

private:
    ValueType value_;
};

/// Represents reading a variable's value by name.
class VariableExpr : public Expr {
public:
    VariableExpr(std::string name, SourceLocation location)
        : Expr(std::move(location)), name_(std::move(name)) {}

    [[nodiscard]] const std::string& getName() const noexcept { return name_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitVariableExpr(*this); }

private:
    std::string name_;
};

/// Represents a binary operation (e.g., a + b, x == y).
class BinaryExpr : public Expr {
public:
    BinaryExpr(std::string op, std::unique_ptr<Expr> left, std::unique_ptr<Expr> right, SourceLocation location)
        : Expr(std::move(location))
        , op_(std::move(op))
        , left_(std::move(left))
        , right_(std::move(right)) {}

    [[nodiscard]] const std::string& getOp() const noexcept { return op_; }
    [[nodiscard]] const Expr& getLeft() const noexcept { return *left_; }
    [[nodiscard]] const Expr& getRight() const noexcept { return *right_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitBinaryExpr(*this); }

private:
    std::string op_;
    std::unique_ptr<Expr> left_;
    std::unique_ptr<Expr> right_;
};

/// Represents a unary operation (e.g., -x, !flag).
class UnaryExpr : public Expr {
public:
    UnaryExpr(std::string op, std::unique_ptr<Expr> right, SourceLocation location)
        : Expr(std::move(location)), op_(std::move(op)), right_(std::move(right)) {}

    [[nodiscard]] const std::string& getOp() const noexcept { return op_; }
    [[nodiscard]] const Expr& getRight() const noexcept { return *right_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitUnaryExpr(*this); }

private:
    std::string op_;
    std::unique_ptr<Expr> right_;
};

/// Represents variable assignment (e.g., x = 10).
class AssignmentExpr : public Expr {
public:
    AssignmentExpr(std::string name, std::unique_ptr<Expr> value, SourceLocation location)
        : Expr(std::move(location)), name_(std::move(name)), value_(std::move(value)) {}

    [[nodiscard]] const std::string& getName() const noexcept { return name_; }
    [[nodiscard]] const Expr& getValue() const noexcept { return *value_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitAssignmentExpr(*this); }

private:
    std::string name_;
    std::unique_ptr<Expr> value_;
};

/// Represents a function call expression (e.g., add(2, 3)).
class CallExpr : public Expr {
public:
    CallExpr(std::unique_ptr<Expr> callee, std::vector<std::unique_ptr<Expr>> arguments, SourceLocation location)
        : Expr(std::move(location)), callee_(std::move(callee)), arguments_(std::move(arguments)) {}

    [[nodiscard]] const Expr& getCallee() const noexcept { return *callee_; }
    [[nodiscard]] const std::vector<std::unique_ptr<Expr>>& getArguments() const noexcept { return arguments_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitCallExpr(*this); }

private:
    std::unique_ptr<Expr> callee_;
    std::vector<std::unique_ptr<Expr>> arguments_;
};

/// Represents an array literal declaration (e.g., [1, 2, 3, 4]).
class ArrayExpr : public Expr {
public:
    ArrayExpr(std::vector<std::unique_ptr<Expr>> elements, SourceLocation location)
        : Expr(std::move(location)), elements_(std::move(elements)) {}

    [[nodiscard]] const std::vector<std::unique_ptr<Expr>>& getElements() const noexcept { return elements_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitArrayExpr(*this); }

private:
    std::vector<std::unique_ptr<Expr>> elements_;
};

/// Represents indexing into an array (e.g., arr[2]).
class IndexExpr : public Expr {
public:
    IndexExpr(std::unique_ptr<Expr> array, std::unique_ptr<Expr> index, SourceLocation location)
        : Expr(std::move(location)), array_(std::move(array)), index_(std::move(index)) {}

    [[nodiscard]] const Expr& getArray() const noexcept { return *array_; }
    [[nodiscard]] const Expr& getIndex() const noexcept { return *index_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitIndexExpr(*this); }

private:
    std::unique_ptr<Expr> array_;
    std::unique_ptr<Expr> index_;
};

// ============================================================================
// Concrete Statement Nodes
// ============================================================================

/// Represents a variable declaration statement (e.g., let age = 20;).
class LetStmt : public Stmt {
public:
    LetStmt(std::string name, std::unique_ptr<Expr> initializer, SourceLocation location)
        : Stmt(std::move(location)), name_(std::move(name)), initializer_(std::move(initializer)) {}

    [[nodiscard]] const std::string& getName() const noexcept { return name_; }
    
    /// Initializer is optional, e.g. if we support uninitialized variables in the future.
    [[nodiscard]] const Expr* getInitializer() const noexcept { return initializer_.get(); }

    void accept(ASTVisitor& visitor) const override { visitor.visitLetStmt(*this); }

private:
    std::string name_;
    std::unique_ptr<Expr> initializer_;
};

/// Represents a block statement containing a list of nested statements (e.g., { stmt1; stmt2; }).
class BlockStmt : public Stmt {
public:
    BlockStmt(std::vector<std::unique_ptr<Stmt>> statements, SourceLocation location)
        : Stmt(std::move(location)), statements_(std::move(statements)) {}

    [[nodiscard]] const std::vector<std::unique_ptr<Stmt>>& getStatements() const noexcept { return statements_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitBlockStmt(*this); }

private:
    std::vector<std::unique_ptr<Stmt>> statements_;
};

/// Represents an if-else condition block (e.g., if(x) { ... } else { ... }).
class IfStmt : public Stmt {
public:
    IfStmt(std::unique_ptr<Expr> condition,
           std::unique_ptr<Stmt> thenBranch,
           std::unique_ptr<Stmt> elseBranch,
           SourceLocation location)
        : Stmt(std::move(location))
        , condition_(std::move(condition))
        , thenBranch_(std::move(thenBranch))
        , elseBranch_(std::move(elseBranch)) {}

    [[nodiscard]] const Expr& getCondition() const noexcept { return *condition_; }
    [[nodiscard]] const Stmt& getThenBranch() const noexcept { return *thenBranch_; }
    [[nodiscard]] const Stmt* getElseBranch() const noexcept { return elseBranch_.get(); } // Can be nullptr

    void accept(ASTVisitor& visitor) const override { visitor.visitIfStmt(*this); }

private:
    std::unique_ptr<Expr> condition_;
    std::unique_ptr<Stmt> thenBranch_;
    std::unique_ptr<Stmt> elseBranch_;
};

/// Represents a while loop (e.g., while(condition) { ... }).
class WhileStmt : public Stmt {
public:
    WhileStmt(std::unique_ptr<Expr> condition, std::unique_ptr<Stmt> body, SourceLocation location)
        : Stmt(std::move(location)), condition_(std::move(condition)), body_(std::move(body)) {}

    [[nodiscard]] const Expr& getCondition() const noexcept { return *condition_; }
    [[nodiscard]] const Stmt& getBody() const noexcept { return *body_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitWhileStmt(*this); }

private:
    std::unique_ptr<Expr> condition_;
    std::unique_ptr<Stmt> body_;
};

/// Represents a for loop (e.g., for(let i=0; i<10; i=i+1) { ... }).
class ForStmt : public Stmt {
public:
    ForStmt(std::unique_ptr<Stmt> initializer,
            std::unique_ptr<Expr> condition,
            std::unique_ptr<Expr> increment,
            std::unique_ptr<Stmt> body,
            SourceLocation location)
        : Stmt(std::move(location))
        , initializer_(std::move(initializer)) // Can be nullptr
        , condition_(std::move(condition))     // Can be nullptr
        , increment_(std::move(increment))     // Can be nullptr
        , body_(std::move(body)) {}

    [[nodiscard]] const Stmt* getInitializer() const noexcept { return initializer_.get(); }
    [[nodiscard]] const Expr* getCondition() const noexcept { return condition_.get(); }
    [[nodiscard]] const Expr* getIncrement() const noexcept { return increment_.get(); }
    [[nodiscard]] const Stmt& getBody() const noexcept { return *body_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitForStmt(*this); }

private:
    std::unique_ptr<Stmt> initializer_;
    std::unique_ptr<Expr> condition_;
    std::unique_ptr<Expr> increment_;
    std::unique_ptr<Stmt> body_;
};

/// Represents a function declaration statement (e.g., func add(a, b) { ... }).
class FuncStmt : public Stmt {
public:
    FuncStmt(std::string name, std::vector<std::string> params, std::unique_ptr<BlockStmt> body, SourceLocation location)
        : Stmt(std::move(location))
        , name_(std::move(name))
        , params_(std::move(params))
        , body_(std::move(body)) {}

    [[nodiscard]] const std::string& getName() const noexcept { return name_; }
    [[nodiscard]] const std::vector<std::string>& getParams() const noexcept { return params_; }
    [[nodiscard]] const BlockStmt& getBody() const noexcept { return *body_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitFuncStmt(*this); }

private:
    std::string name_;
    std::vector<std::string> params_;
    std::unique_ptr<BlockStmt> body_;
};

/// Represents a return statement (e.g., return a + b;).
class ReturnStmt : public Stmt {
public:
    ReturnStmt(std::unique_ptr<Expr> value, SourceLocation location)
        : Stmt(std::move(location)), value_(std::move(value)) {}

    /// Return value can be nullptr for empty returns.
    [[nodiscard]] const Expr* getValue() const noexcept { return value_.get(); }

    void accept(ASTVisitor& visitor) const override { visitor.visitReturnStmt(*this); }

private:
    std::unique_ptr<Expr> value_;
};

/// Represents a print statement (e.g., print("hello");).
class PrintStmt : public Stmt {
public:
    PrintStmt(std::unique_ptr<Expr> expression, SourceLocation location)
        : Stmt(std::move(location)), expression_(std::move(expression)) {}

    [[nodiscard]] const Expr& getExpression() const noexcept { return *expression_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitPrintStmt(*this); }

private:
    std::unique_ptr<Expr> expression_;
};

/// Represents a standalone expression evaluated as a statement (e.g., function calls, assignment).
class ExpressionStmt : public Stmt {
public:
    ExpressionStmt(std::unique_ptr<Expr> expression, SourceLocation location)
        : Stmt(std::move(location)), expression_(std::move(expression)) {}

    [[nodiscard]] const Expr& getExpression() const noexcept { return *expression_; }

    void accept(ASTVisitor& visitor) const override { visitor.visitExpressionStmt(*this); }

private:
    std::unique_ptr<Expr> expression_;
};

} // namespace Nova

#endif // NOVA_AST_AST_HPP
