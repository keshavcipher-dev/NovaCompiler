// ============================================================================
// Nova Compiler — AST Printer
// ============================================================================
// A diagnostic utility that traverses the AST and prints it as a formatted
// Lisp-like S-expression. This makes it trivial to check if operator
// precedence and statement hierarchies are parsed correctly.
//
// Examples:
//   "let x = 5 + 3;"  →  (let x (+ 5 3))
//   "if (a) { b; }"   →  (if a (block b))
// ============================================================================

#ifndef NOVA_AST_AST_PRINTER_HPP
#define NOVA_AST_AST_PRINTER_HPP

#include <Nova/AST/AST.hpp>

#include <string>
#include <sstream>

namespace Nova {

class ASTPrinter : public ASTVisitor {
public:
    /// Print any ASTNode and return its string representation.
    std::string print(const ASTNode& node) {
        result_.clear();
        node.accept(*this);
        return result_;
    }

    // -- Expression Visits ---------------------------------------------------

    void visitLiteralExpr(const LiteralExpr& expr) override {
        // Use std::visit to extract value from the variant and print it.
        std::visit([this](auto&& val) {
            using T = std::decay_t<decltype(val)>;
            if constexpr (std::is_same_v<T, std::string>) {
                // Keep the quotes for visual strings
                result_ += val;
            } else if constexpr (std::is_same_v<T, bool>) {
                result_ += val ? "true" : "false";
            } else if constexpr (std::is_same_v<T, char>) {
                result_ += "'";
                result_ += val;
                result_ += "'";
            } else {
                result_ += std::to_string(val);
            }
        }, expr.getValue());
    }

    void visitVariableExpr(const VariableExpr& expr) override {
        result_ += expr.getName();
    }

    void visitBinaryExpr(const BinaryExpr& expr) override {
        result_ += "(" + expr.getOp() + " ";
        expr.getLeft().accept(*this);
        result_ += " ";
        expr.getRight().accept(*this);
        result_ += ")";
    }

    void visitUnaryExpr(const UnaryExpr& expr) override {
        result_ += "(" + expr.getOp();
        expr.getRight().accept(*this);
        result_ += ")";
    }

    void visitAssignmentExpr(const AssignmentExpr& expr) override {
        result_ += "(= " + expr.getName() + " ";
        expr.getValue().accept(*this);
        result_ += ")";
    }

    void visitCallExpr(const CallExpr& expr) override {
        result_ += "(call ";
        expr.getCallee().accept(*this);
        for (const auto& arg : expr.getArguments()) {
            result_ += " ";
            arg->accept(*this);
        }
        result_ += ")";
    }

    void visitArrayExpr(const ArrayExpr& expr) override {
        result_ += "[";
        bool first = true;
        for (const auto& elem : expr.getElements()) {
            if (!first) result_ += ", ";
            first = false;
            elem->accept(*this);
        }
        result_ += "]";
    }

    void visitIndexExpr(const IndexExpr& expr) override {
        result_ += "(index ";
        expr.getArray().accept(*this);
        result_ += " ";
        expr.getIndex().accept(*this);
        result_ += ")";
    }

    // -- Statement Visits ----------------------------------------------------

    void visitLetStmt(const LetStmt& stmt) override {
        result_ += "(let " + stmt.getName();
        if (stmt.getInitializer()) {
            result_ += " ";
            stmt.getInitializer()->accept(*this);
        }
        result_ += ")";
    }

    void visitBlockStmt(const BlockStmt& stmt) override {
        result_ += "(block";
        for (const auto& subStmt : stmt.getStatements()) {
            result_ += " ";
            subStmt->accept(*this);
        }
        result_ += ")";
    }

    void visitIfStmt(const IfStmt& stmt) override {
        result_ += "(if ";
        stmt.getCondition().accept(*this);
        result_ += " ";
        stmt.getThenBranch().accept(*this);
        if (stmt.getElseBranch()) {
            result_ += " ";
            stmt.getElseBranch()->accept(*this);
        }
        result_ += ")";
    }

    void visitWhileStmt(const WhileStmt& stmt) override {
        result_ += "(while ";
        stmt.getCondition().accept(*this);
        result_ += " ";
        stmt.getBody().accept(*this);
        result_ += ")";
    }

    void visitForStmt(const ForStmt& stmt) override {
        result_ += "(for ";
        if (stmt.getInitializer()) {
            stmt.getInitializer()->accept(*this);
        } else {
            result_ += "nil";
        }
        result_ += " ";
        if (stmt.getCondition()) {
            stmt.getCondition()->accept(*this);
        } else {
            result_ += "true";
        }
        result_ += " ";
        if (stmt.getIncrement()) {
            stmt.getIncrement()->accept(*this);
        } else {
            result_ += "nil";
        }
        result_ += " ";
        stmt.getBody().accept(*this);
        result_ += ")";
    }

    void visitFuncStmt(const FuncStmt& stmt) override {
        result_ += "(func " + stmt.getName() + " (";
        bool first = true;
        for (const auto& param : stmt.getParams()) {
            if (!first) result_ += " ";
            first = false;
            result_ += param;
        }
        result_ += ") ";
        stmt.getBody().accept(*this);
        result_ += ")";
    }

    void visitReturnStmt(const ReturnStmt& stmt) override {
        result_ += "(return";
        if (stmt.getValue()) {
            result_ += " ";
            stmt.getValue()->accept(*this);
        }
        result_ += ")";
    }

    void visitPrintStmt(const PrintStmt& stmt) override {
        result_ += "(print ";
        stmt.getExpression().accept(*this);
        result_ += ")";
    }

    void visitExpressionStmt(const ExpressionStmt& stmt) override {
        stmt.getExpression().accept(*this);
    }

private:
    std::string result_;
};

} // namespace Nova

#endif // NOVA_AST_PRINTER_HPP
