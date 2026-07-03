// ============================================================================
// Nova Compiler — Token
// ============================================================================
// Defines the TokenType enum and Token struct — the output of the Lexer
// and the input to the Parser.
//
// DESIGN DECISIONS:
// • TokenType is an enum class (scoped enum) for type safety. This prevents
//   accidentally comparing a TokenType with an int or using it where an int
//   is expected. Every production compiler uses this pattern.
// • We provide tokenTypeToString() for debugging and test output. When you
//   print a token table, you want to see "IntegerLiteral" not "3".
// • Token is a struct (not class) because it's a value type with no invariants.
//   All fields are public. This is the same design choice as Clang's Token.
// • The lexeme stores the raw source text of the token. For "42", the lexeme
//   is "42". For "let", the lexeme is "let". This is redundant for keywords
//   and operators (the type tells you everything), but storing it uniformly
//   simplifies debugging and error messages enormously.
//
// INTERVIEW TALKING POINT:
// "A Token is the fundamental unit that bridges the Lexer and Parser. It
//  carries three pieces of information: what kind of token it is (type),
//  what the actual text was (lexeme), and where it came from (location).
//  This triple is sufficient for all downstream phases."
// ============================================================================

#ifndef NOVA_LEXER_TOKEN_HPP
#define NOVA_LEXER_TOKEN_HPP

#include <Nova/Utils/SourceLocation.hpp>

#include <ostream>       // std::ostream
#include <string>        // std::string
#include <string_view>   // std::string_view

namespace Nova {

// ============================================================================
// TokenType — Every possible token in the Nova language
// ============================================================================
// Organization:
//   1. Literals    — values that appear directly in code
//   2. Identifiers — user-defined names
//   3. Keywords    — reserved words with special meaning
//   4. Operators   — arithmetic, comparison, logical, assignment
//   5. Delimiters  — structural punctuation
//   6. Special     — EOF and error tokens
//
// WHY THIS ORDER?
// Literals and identifiers are the most common tokens in any program.
// Listing them first makes the enum easier to read and matches the
// frequency you'll encounter them during development.
// ============================================================================

enum class TokenType {
    // -- Literals -------------------------------------------------------------
    IntegerLiteral,     // 42, 0, 100
    FloatLiteral,       // 3.14, 0.5
    StringLiteral,      // "hello world"
    CharLiteral,        // 'a', '\n'
    BooleanLiteral,     // true, false

    // -- Identifiers ----------------------------------------------------------
    Identifier,         // myVar, foo, _count

    // -- Keywords -------------------------------------------------------------
    // Each keyword gets its own token type. This means the Parser never has
    // to compare strings — it just checks the TokenType enum. This is both
    // faster and less error-prone than string comparison.
    Let,                // let
    If,                 // if
    Else,               // else
    While,              // while
    For,                // for
    Func,               // func
    Return,             // return
    Print,              // print

    // -- Operators: Arithmetic ------------------------------------------------
    Plus,               // +
    Minus,              // -
    Star,               // *
    Slash,              // /
    Percent,            // %

    // -- Operators: Comparison ------------------------------------------------
    EqualEqual,         // ==
    BangEqual,          // !=
    Less,               // <
    Greater,            // >
    LessEqual,          // <=
    GreaterEqual,       // >=

    // -- Operators: Logical ---------------------------------------------------
    AmpAmp,             // &&
    PipePipe,           // ||
    Bang,               // !

    // -- Assignment -----------------------------------------------------------
    Equal,              // =

    // -- Delimiters -----------------------------------------------------------
    LeftParen,          // (
    RightParen,         // )
    LeftBrace,          // {
    RightBrace,         // }
    LeftBracket,        // [
    RightBracket,       // ]
    Semicolon,          // ;
    Comma,              // ,

    // -- Special --------------------------------------------------------------
    Eof,                // End of file — signals the Parser to stop.
    Unknown             // Unrecognized character — used for error recovery.
};

// ============================================================================
// tokenTypeToString — Human-readable name for each TokenType
// ============================================================================
// Used in:
//   - Token dump tables (the main.cpp output)
//   - Test assertions (expected vs. actual)
//   - Debug logging
//
// Returns a string_view (no allocation) pointing to a string literal
// (which has static storage duration and lives for the entire program).
// ============================================================================

[[nodiscard]] constexpr std::string_view tokenTypeToString(TokenType type) {
    switch (type) {
        // Literals
        case TokenType::IntegerLiteral:  return "IntegerLiteral";
        case TokenType::FloatLiteral:    return "FloatLiteral";
        case TokenType::StringLiteral:   return "StringLiteral";
        case TokenType::CharLiteral:     return "CharLiteral";
        case TokenType::BooleanLiteral:  return "BooleanLiteral";

        // Identifier
        case TokenType::Identifier:      return "Identifier";

        // Keywords
        case TokenType::Let:             return "Let";
        case TokenType::If:              return "If";
        case TokenType::Else:            return "Else";
        case TokenType::While:           return "While";
        case TokenType::For:             return "For";
        case TokenType::Func:            return "Func";
        case TokenType::Return:          return "Return";
        case TokenType::Print:           return "Print";

        // Operators
        case TokenType::Plus:            return "Plus";
        case TokenType::Minus:           return "Minus";
        case TokenType::Star:            return "Star";
        case TokenType::Slash:           return "Slash";
        case TokenType::Percent:         return "Percent";
        case TokenType::EqualEqual:      return "EqualEqual";
        case TokenType::BangEqual:       return "BangEqual";
        case TokenType::Less:            return "Less";
        case TokenType::Greater:         return "Greater";
        case TokenType::LessEqual:       return "LessEqual";
        case TokenType::GreaterEqual:    return "GreaterEqual";
        case TokenType::AmpAmp:          return "AmpAmp";
        case TokenType::PipePipe:        return "PipePipe";
        case TokenType::Bang:            return "Bang";

        // Assignment
        case TokenType::Equal:           return "Equal";

        // Delimiters
        case TokenType::LeftParen:       return "LeftParen";
        case TokenType::RightParen:      return "RightParen";
        case TokenType::LeftBrace:       return "LeftBrace";
        case TokenType::RightBrace:      return "RightBrace";
        case TokenType::LeftBracket:     return "LeftBracket";
        case TokenType::RightBracket:    return "RightBracket";
        case TokenType::Semicolon:       return "Semicolon";
        case TokenType::Comma:           return "Comma";

        // Special
        case TokenType::Eof:             return "Eof";
        case TokenType::Unknown:         return "Unknown";
    }
    return "Unknown";
}

// ============================================================================
// operator<< for TokenType — enables printing to std::ostream
// ============================================================================
// Without this, you can't do: std::cout << TokenType::Let;
// enum class intentionally prevents implicit conversion to int, so we need
// an explicit overload. This delegates to tokenTypeToString().
// ============================================================================

inline std::ostream& operator<<(std::ostream& os, TokenType type) {
    return os << tokenTypeToString(type);
}

// ============================================================================
// Token — A single lexical token
// ============================================================================
// This is the primary output of the Lexer and the primary input to the Parser.
//
// Memory layout (approximately 56 bytes on 64-bit):
//   - type:     4 bytes  (enum, backed by int)
//   - padding:  4 bytes
//   - lexeme:   32 bytes (std::string with SSO)
//   - location: 24 bytes (SourceLocation)
// ============================================================================

struct Token {
    TokenType type;              ///< What kind of token this is.
    std::string lexeme;          ///< The raw source text of the token.
    SourceLocation location;     ///< Where in the source file this token was found.

    /// Construct a token with all fields.
    Token(TokenType type, std::string lexeme, SourceLocation location)
        : type(type)
        , lexeme(std::move(lexeme))
        , location(std::move(location))
    {}

    /// Default constructor — creates an EOF token at position 0:0.
    Token() : type(TokenType::Eof), lexeme(""), location{} {}
};

} // namespace Nova

#endif // NOVA_LEXER_TOKEN_HPP
