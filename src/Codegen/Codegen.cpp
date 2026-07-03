// ============================================================================
// Nova Compiler — Native C Codegen Implementation
// ============================================================================
// Translates type-checked AST nodes into standard, compilable C99 source code.
// Prefixes user symbols with "nova_" to avoid Standard C library collisions.
// ============================================================================

#include <Nova/Codegen/Codegen.hpp>

#include <iostream>
#include <variant>
#include <stdexcept>
#include <cstdint>

namespace Nova {

// ============================================================================
// generate — Main compile entry
// ============================================================================
std::string Codegen::generate(const std::vector<std::unique_ptr<Stmt>>& statements) {
    forwardDecls_.str(""); forwardDecls_.clear();
    functions_.str("");    functions_.clear();
    code_.str("");         code_.clear();
    activeStream_ = &code_;
    varTypes_.clear();
    scopeDepth_ = 0;

    for (const auto& stmt : statements) {
        if (stmt) stmt->accept(*this);
    }

    std::stringstream ss;
    ss << "// ============================================================================\n"
       << "// Compiled Nova Source Code (Phase 7: Native C Codegen)\n"
       << "// ============================================================================\n\n"
       << "#include <stdio.h>\n"
       << "#include <stdlib.h>\n"
       << "#include <stdbool.h>\n"
       << "#include <stdint.h>\n"
       << "#include <string.h>\n\n"

       << "// -- Global Helper Functions --\n"
       << "void print_bool(bool b) {\n"
       << "    printf(b ? \"true\\n\" : \"false\\n\");\n"
       << "}\n\n"

       << "const char* concat_strings(const char* s1, const char* s2) {\n"
       << "    size_t len1 = s1 ? strlen(s1) : 0;\n"
       << "    size_t len2 = s2 ? strlen(s2) : 0;\n"
       << "    char* result = malloc(len1 + len2 + 1);\n"
       << "    if (result) {\n"
       << "        if (s1) memcpy(result, s1, len1);\n"
       << "        if (s2) memcpy(result + len1, s2, len2);\n"
       << "        result[len1 + len2] = '\\0';\n"
       << "    }\n"
       << "    return result;\n"
       << "}\n\n"

       << "const char* concat_string_char(const char* s1, char c2) {\n"
       << "    size_t len1 = s1 ? strlen(s1) : 0;\n"
       << "    char* result = malloc(len1 + 2);\n"
       << "    if (result) {\n"
       << "        if (s1) memcpy(result, s1, len1);\n"
       << "        result[len1] = c2;\n"
       << "        result[len1 + 1] = '\\0';\n"
       << "    }\n"
       << "    return result;\n"
       << "}\n\n"

       << "const char* concat_char_string(char c1, const char* s2) {\n"
       << "    size_t len2 = s2 ? strlen(s2) : 0;\n"
       << "    char* result = malloc(len2 + 2);\n"
       << "    if (result) {\n"
       << "        result[0] = c1;\n"
       << "        if (s2) memcpy(result + 1, s2, len2);\n"
       << "        result[len2 + 1] = '\\0';\n"
       << "    }\n"
       << "    return result;\n"
       << "}\n\n"

       << "// -- Forward Declarations & Prototypes --\n"
       << forwardDecls_.str() << "\n"

       << "// -- Function Definitions --\n"
       << functions_.str() << "\n"

       << "// -- Main Entry --\n"
       << "int main() {\n"
       << code_.str()
       << "    return 0;\n"
       << "}\n";

    return ss.str();
}

// ============================================================================
// Type Deduction Helper
// ============================================================================
std::string Codegen::deduceCType(const Expr& expr) const {
    if (auto* lit = dynamic_cast<const LiteralExpr*>(&expr)) {
        return std::visit([](auto&& val) -> std::string {
            using T = std::decay_t<decltype(val)>;
            if constexpr (std::is_same_v<T, bool>) return "bool";
            else if constexpr (std::is_same_v<T, char>) return "char";
            else if constexpr (std::is_same_v<T, double>) return "double";
            else if constexpr (std::is_same_v<T, int>) return "int64_t";
            else if constexpr (std::is_same_v<T, std::string>) return "const char*";
            return "void";
        }, lit->getValue());
    }

    if (auto* var = dynamic_cast<const VariableExpr*>(&expr)) {
        auto it = varTypes_.find("nova_" + var->getName());
        if (it != varTypes_.end()) return it->second;
        return "int64_t"; // default function parameters type
    }

    if (auto* binary = dynamic_cast<const BinaryExpr*>(&expr)) {
        const std::string& op = binary->getOp();
        if (op == "&&" || op == "||" || op == "==" || op == "!=" ||
            op == "<" || op == "<=" || op == ">" || op == ">=") {
            return "bool";
        }
        if (op == "/") return "double";
        std::string lType = deduceCType(binary->getLeft());
        std::string rType = deduceCType(binary->getRight());
        if (lType == "const char*" || rType == "const char*") return "const char*";
        if (lType == "double" || rType == "double") return "double";
        return "int64_t";
    }

    if (auto* unary = dynamic_cast<const UnaryExpr*>(&expr)) {
        if (unary->getOp() == "!") return "bool";
        return deduceCType(unary->getRight());
    }

    if (auto* call = dynamic_cast<const CallExpr*>(&expr)) {
        if (auto* var = dynamic_cast<const VariableExpr*>(&call->getCallee())) {
            auto it = varTypes_.find("nova_" + var->getName() + "_ret");
            if (it != varTypes_.end()) return it->second;
        }
        return "int64_t";
    }

    if (auto* array = dynamic_cast<const ArrayExpr*>(&expr)) {
        if (array->getElements().empty()) return "void*";
        std::string elemType = deduceCType(*array->getElements()[0]);
        if (elemType.back() == '*') {
            return "void**";
        }
        return elemType + "*";
    }

    if (auto* index = dynamic_cast<const IndexExpr*>(&expr)) {
        std::string arrType = deduceCType(index->getArray());
        if (arrType.length() > 0 && arrType.back() == '*') {
            std::string elemType = arrType.substr(0, arrType.length() - 1);
            if (elemType == "void") return "int64_t";
            return elemType;
        }
        return "int64_t";
    }

    return "int64_t";
}

// ============================================================================
// Expression Code Gen Visitors
// ============================================================================
void Codegen::visitLiteralExpr(const LiteralExpr& expr) {
    std::visit([this](auto&& val) {
        using T = std::decay_t<decltype(val)>;
        if constexpr (std::is_same_v<T, bool>) {
            *activeStream_ << (val ? "true" : "false");
        } else if constexpr (std::is_same_v<T, char>) {
            *activeStream_ << "'" << val << "'";
        } else if constexpr (std::is_same_v<T, double>) {
            *activeStream_ << val;
            if (val == static_cast<double>(static_cast<int64_t>(val))) {
                *activeStream_ << ".0";
            }
        } else if constexpr (std::is_same_v<T, int>) {
            *activeStream_ << val;
        } else if constexpr (std::is_same_v<T, std::string>) {
            *activeStream_ << "\"";
            for (char c : val) {
                if (c == '\n') *activeStream_ << "\\n";
                else if (c == '\t') *activeStream_ << "\\t";
                else if (c == '\r') *activeStream_ << "\\r";
                else if (c == '\\') *activeStream_ << "\\\\";
                else if (c == '\"') *activeStream_ << "\\\"";
                else *activeStream_ << c;
            }
            *activeStream_ << "\"";
        }
    }, expr.getValue());
}

void Codegen::visitVariableExpr(const VariableExpr& expr) {
    *activeStream_ << "nova_" << expr.getName();
}

void Codegen::visitBinaryExpr(const BinaryExpr& expr) {
    const std::string& op = expr.getOp();
    std::string lType = deduceCType(expr.getLeft());
    std::string rType = deduceCType(expr.getRight());

    if (op == "+" && (lType == "const char*" || rType == "const char*")) {
        if (lType == "const char*" && rType == "const char*") {
            *activeStream_ << "concat_strings(";
            expr.getLeft().accept(*this);
            *activeStream_ << ", ";
            expr.getRight().accept(*this);
            *activeStream_ << ")";
        } else if (lType == "const char*" && rType == "char") {
            *activeStream_ << "concat_string_char(";
            expr.getLeft().accept(*this);
            *activeStream_ << ", ";
            expr.getRight().accept(*this);
            *activeStream_ << ")";
        } else if (lType == "char" && rType == "const char*") {
            *activeStream_ << "concat_char_string(";
            expr.getLeft().accept(*this);
            *activeStream_ << ", ";
            expr.getRight().accept(*this);
            *activeStream_ << ")";
        }
        return;
    }

    *activeStream_ << "(";
    expr.getLeft().accept(*this);
    *activeStream_ << " " << op << " ";
    expr.getRight().accept(*this);
    *activeStream_ << ")";
}

void Codegen::visitUnaryExpr(const UnaryExpr& expr) {
    *activeStream_ << "(" << expr.getOp();
    expr.getRight().accept(*this);
    *activeStream_ << ")";
}

void Codegen::visitAssignmentExpr(const AssignmentExpr& expr) {
    *activeStream_ << "nova_" << expr.getName() << " = ";
    expr.getValue().accept(*this);
}

void Codegen::visitCallExpr(const CallExpr& expr) {
    expr.getCallee().accept(*this);
    *activeStream_ << "(";
    for (std::size_t i = 0; i < expr.getArguments().size(); ++i) {
        if (i > 0) *activeStream_ << ", ";
        expr.getArguments()[i]->accept(*this);
    }
    *activeStream_ << ")";
}

void Codegen::visitArrayExpr(const ArrayExpr& expr) {
    if (expr.getElements().empty()) {
        *activeStream_ << "NULL";
        return;
    }
    std::string elemType = deduceCType(*expr.getElements()[0]);
    if (elemType.back() == '*') {
        elemType = "void*";
    }

    *activeStream_ << "(" << elemType << "[]){";
    for (std::size_t i = 0; i < expr.getElements().size(); ++i) {
        if (i > 0) *activeStream_ << ", ";
        expr.getElements()[i]->accept(*this);
    }
    *activeStream_ << "}";
}

void Codegen::visitIndexExpr(const IndexExpr& expr) {
    std::string arrType = deduceCType(expr.getArray());
    std::string elemType = "int64_t";
    if (arrType.length() > 0 && arrType.back() == '*') {
        elemType = arrType.substr(0, arrType.length() - 1);
        if (elemType == "void") elemType = "int64_t";
    }

    *activeStream_ << "((" << elemType << "*)(";
    expr.getArray().accept(*this);
    *activeStream_ << "))[";
    expr.getIndex().accept(*this);
    *activeStream_ << "]";
}

// ============================================================================
// Statement Code Gen Visitors
// ============================================================================
void Codegen::visitLetStmt(const LetStmt& stmt) {
    std::string type = "int64_t";
    if (stmt.getInitializer()) {
        type = deduceCType(*stmt.getInitializer());
    }

    varTypes_["nova_" + stmt.getName()] = type;

    if (scopeDepth_ == 0) {
        // Global variables must be declared in global section and assigned in main()
        forwardDecls_ << type << " nova_" << stmt.getName() << ";\n";
        *activeStream_ << "    nova_" << stmt.getName() << " = ";
        if (stmt.getInitializer()) {
            stmt.getInitializer()->accept(*this);
        } else {
            *activeStream_ << "0";
        }
        *activeStream_ << ";\n";
    } else {
        // Local variables declared directly inside scope block
        *activeStream_ << "    " << type << " nova_" << stmt.getName() << " = ";
        if (stmt.getInitializer()) {
            stmt.getInitializer()->accept(*this);
        } else {
            *activeStream_ << "0";
        }
        *activeStream_ << ";\n";
    }
}

void Codegen::visitBlockStmt(const BlockStmt& stmt) {
    *activeStream_ << "    {\n";
    for (const auto& s : stmt.getStatements()) {
        if (s) s->accept(*this);
    }
    *activeStream_ << "    }\n";
}

void Codegen::visitIfStmt(const IfStmt& stmt) {
    *activeStream_ << "    if (";
    stmt.getCondition().accept(*this);
    *activeStream_ << ") {\n";
    stmt.getThenBranch().accept(*this);
    *activeStream_ << "    }";

    if (stmt.getElseBranch()) {
        *activeStream_ << " else {\n";
        stmt.getElseBranch()->accept(*this);
        *activeStream_ << "    }";
    }
    *activeStream_ << "\n";
}

void Codegen::visitWhileStmt(const WhileStmt& stmt) {
    *activeStream_ << "    while (";
    stmt.getCondition().accept(*this);
    *activeStream_ << ") {\n";
    stmt.getBody().accept(*this);
    *activeStream_ << "    }\n";
}

void Codegen::visitForStmt(const ForStmt& stmt) {
    *activeStream_ << "    {\n";
    if (stmt.getInitializer()) {
        stmt.getInitializer()->accept(*this);
    }
    *activeStream_ << "        while (";
    if (stmt.getCondition()) {
        stmt.getCondition()->accept(*this);
    } else {
        *activeStream_ << "true";
    }
    *activeStream_ << ") {\n";

    stmt.getBody().accept(*this);

    if (stmt.getIncrement()) {
        *activeStream_ << "            ";
        stmt.getIncrement()->accept(*this);
        *activeStream_ << ";\n";
    }
    *activeStream_ << "        }\n";
    *activeStream_ << "    }\n";
}

void Codegen::visitFuncStmt(const FuncStmt& stmt) {
    std::string retType = "void";
    // Infer function return type by searching for return statements in body
    for (const auto& s : stmt.getBody().getStatements()) {
        if (auto* ret = dynamic_cast<const ReturnStmt*>(s.get())) {
            if (ret->getValue()) {
                retType = deduceCType(*ret->getValue());
            }
        }
    }

    varTypes_["nova_" + stmt.getName() + "_ret"] = retType;

    std::stringstream sig;
    sig << retType << " nova_" << stmt.getName() << "(";
    for (std::size_t i = 0; i < stmt.getParams().size(); ++i) {
        if (i > 0) sig << ", ";
        sig << "int64_t nova_" << stmt.getParams()[i];
        varTypes_["nova_" + stmt.getParams()[i]] = "int64_t";
    }
    sig << ")";

    forwardDecls_ << sig.str() << ";\n";

    // Redirect compilation output to functions_ stringstream
    std::stringstream* prevStream = activeStream_;
    activeStream_ = &functions_;

    *activeStream_ << "\n" << sig.str() << " {\n";
    scopeDepth_++;
    for (const auto& s : stmt.getBody().getStatements()) {
        if (s) s->accept(*this);
    }
    scopeDepth_--;
    *activeStream_ << "}\n";

    activeStream_ = prevStream;
}

void Codegen::visitReturnStmt(const ReturnStmt& stmt) {
    *activeStream_ << "    return";
    if (stmt.getValue()) {
        *activeStream_ << " ";
        stmt.getValue()->accept(*this);
    }
    *activeStream_ << ";\n";
}

void Codegen::visitPrintStmt(const PrintStmt& stmt) {
    std::string type = deduceCType(stmt.getExpression());
    *activeStream_ << "    ";
    if (type == "bool") {
        *activeStream_ << "print_bool(";
        stmt.getExpression().accept(*this);
        *activeStream_ << ");\n";
    } else if (type == "int64_t") {
        *activeStream_ << "printf(\"%lld\\n\", ";
        stmt.getExpression().accept(*this);
        *activeStream_ << ");\n";
    } else if (type == "double") {
        *activeStream_ << "printf(\"%f\\n\", ";
        stmt.getExpression().accept(*this);
        *activeStream_ << ");\n";
    } else if (type == "char") {
        *activeStream_ << "printf(\"%c\\n\", ";
        stmt.getExpression().accept(*this);
        *activeStream_ << ");\n";
    } else if (type == "const char*") {
        *activeStream_ << "printf(\"%s\\n\", ";
        stmt.getExpression().accept(*this);
        *activeStream_ << ");\n";
    } else {
        *activeStream_ << "printf(\"%p\\n\", ";
        stmt.getExpression().accept(*this);
        *activeStream_ << ");\n";
    }
}

void Codegen::visitExpressionStmt(const ExpressionStmt& stmt) {
    *activeStream_ << "    ";
    stmt.getExpression().accept(*this);
    *activeStream_ << ";\n";
}

} // namespace Nova
