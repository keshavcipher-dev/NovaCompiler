// ============================================================================
// Nova Compiler — Parser
// ============================================================================
// Declares the recursive descent parser class which builds the AST.
//
// DESIGN DECISIONS:
// • Statement parsing is handled via top-down recursive descent.
// • Expression parsing uses Pratt Parsing (Top-Down Operator Precedence).
// • Precedence levels are declared as an enum class, which binds operators
//   to their correct binding strength.
// • We throw a private ParseError struct internally to unwind recursive calls
//   on syntax errors, catching it at the statement level for synchronization.
// ============================================================================

#ifndef NOVA_PARSER_PARSER_HPP
#define NOVA_PARSER_PARSER_HPP

#include <Nova/Lexer/Token.hpp>
#include <Nova/AST/AST.hpp>

#include <vector>
#include <memory>
#include <stdexcept>

namespace Nova {

// Forward declaration
class ErrorReporter;

/// Precedence levels for Pratt parsing.
/// Ordered from lowest binding power to highest.
enum class Precedence {
    Lowest = 0,
    Assignment,  // =
    Logical,     // &&, ||
    Comparison,  // ==, !=, <, >, <=, >=
    Sum,         // +, -
    Product,     // *, /, %
    Prefix,      // -x, !x
    Call,        // f(x)
    Index        // arr[i]
};

class Parser {
public:
    /// Create a parser using a pre-tokenized stream.
    /// @param tokens    The list of tokens (must end with TokenType::Eof).
    /// @param reporter  The ErrorReporter to output syntax diagnostics.
    Parser(std::vector<Token> tokens, ErrorReporter& reporter);

    /// Parse the entire token stream into a sequence of top-level statements.
    std::vector<std::unique_ptr<Stmt>> parse();

private:
    // -- Exception for Error Recovery -----------------------------------------
    // Throwing this unwinds the call stack back to a synchronization point.
    struct ParseError : public std::runtime_error {
        ParseError() : std::runtime_error("Parse error") {}
    };

    // -- Token Stream Utilities -----------------------------------------------
    [[nodiscard]] const Token& peek() const noexcept;
    [[nodiscard]] const Token& peekNext() const noexcept;
    [[nodiscard]] const Token& previous() const noexcept;
    [[nodiscard]] bool isAtEnd() const noexcept;
    const Token& advance() noexcept;
    [[nodiscard]] bool check(TokenType type) const noexcept;
    bool match(TokenType type) noexcept;
    const Token& consume(TokenType type, const std::string& message);
    void synchronize() noexcept;

    // -- Statement Parsing ----------------------------------------------------
    std::unique_ptr<Stmt> parseDeclaration();
    std::unique_ptr<Stmt> parseLetDeclaration();
    std::unique_ptr<Stmt> parseFuncDeclaration();
    std::unique_ptr<Stmt> parseStatement();
    std::unique_ptr<Stmt> parseBlock();
    std::unique_ptr<Stmt> parseIfStatement();
    std::unique_ptr<Stmt> parseWhileStatement();
    std::unique_ptr<Stmt> parseForStatement();
    std::unique_ptr<Stmt> parseReturnStatement();
    std::unique_ptr<Stmt> parsePrintStatement();
    std::unique_ptr<Stmt> parseExpressionStatement();

    // -- Pratt Expression Parsing ---------------------------------------------
    std::unique_ptr<Expr> parseExpression(Precedence precedence);
    
    // Null Denotation (Prefix) parsers
    std::unique_ptr<Expr> parsePrefixFn();
    std::unique_ptr<Expr> parseIdentifier();
    std::unique_ptr<Expr> parseLiteral();
    std::unique_ptr<Expr> parsePrefixExpr();
    std::unique_ptr<Expr> parseGroupedExpr();
    std::unique_ptr<Expr> parseArrayLiteral();

    // Left Denotation (Infix) parsers
    std::unique_ptr<Expr> parseInfixFn(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseBinaryExpr(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseAssignmentExpr(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseCallExpr(std::unique_ptr<Expr> left);
    std::unique_ptr<Expr> parseIndexExpr(std::unique_ptr<Expr> left);

    // -- Precedence Helpers ---------------------------------------------------
    [[nodiscard]] Precedence getPrecedence(TokenType type) const noexcept;
    [[nodiscard]] Precedence peekPrecedence() const noexcept;

    // -- Error Handling Helper ------------------------------------------------
    ParseError error(const Token& token, const std::string& message);

    // -- State ----------------------------------------------------------------
    std::vector<Token> tokens_;
    std::size_t current_ = 0;
    ErrorReporter& reporter_;
};

} // namespace Nova

#endif // NOVA_PARSER_PARSER_HPP
