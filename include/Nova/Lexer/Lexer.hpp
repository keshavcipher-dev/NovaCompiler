// ============================================================================
// Nova Compiler — Lexer (Scanner)
// ============================================================================
// The Lexer converts raw source text into a stream of Tokens.
//
// ALGORITHM: Hand-Written Scanner with Single-Character Lookahead
//
// This is the same approach used by GCC, Clang, V8 (JavaScript), and Go.
// We chose it over alternatives for these reasons:
//
// | Approach          | Pros                              | Cons                       |
// |-------------------|-----------------------------------|----------------------------|
// | Hand-written      | Full control, best errors, fast   | More code to write         |
// | Regex-based       | Concise                           | Poor errors, slower        |
// | Generator (Flex)  | Automatic from grammar            | External dependency, poor  |
// |                   |                                   | error messages, hard to    |
// |                   |                                   | debug                      |
//
// The scanner maintains a "cursor" (current_) that advances through the source
// text character by character. At each position, it uses the current character
// to decide which scanning routine to call:
//
//   Letter/underscore → scanIdentifierOrKeyword()
//   Digit             → scanNumber()
//   '"'               → scanString()
//   '\''              → scanChar()
//   Operator char     → scanOperator() / return single-char token
//   Whitespace        → skip and continue
//   '/'               → could be division, line comment, or block comment
//
// INVARIANT: After each call to nextToken(), current_ points to the first
// character of the NEXT token (or past the end of the source).
//
// TIME COMPLEXITY:  O(n) where n = length of source text
// SPACE COMPLEXITY: O(n) for the output token vector
// ============================================================================

#ifndef NOVA_LEXER_LEXER_HPP
#define NOVA_LEXER_LEXER_HPP

#include <Nova/Lexer/Token.hpp>
#include <Nova/Utils/SourceLocation.hpp>

#include <string_view>                     // std::string_view
#include <vector>                          // std::vector
#include <unordered_map>                   // std::unordered_map

namespace Nova {

// Forward declarations — avoid including the full headers.
class SourceFile;
class ErrorReporter;

/// Lexical analyzer for the Nova programming language.
/// Converts source text into a sequence of tokens.
class Lexer {
public:
    // -- Construction ---------------------------------------------------------

    /// Create a Lexer for the given source file.
    /// @param sourceFile  The source file to tokenize (must outlive the Lexer).
    /// @param reporter    Error reporter for diagnostics (must outlive the Lexer).
    Lexer(const SourceFile& sourceFile, ErrorReporter& reporter);

    // -- Primary Interface ----------------------------------------------------

    /// Tokenize the entire source file.
    /// Returns a vector of tokens, always ending with an Eof token.
    /// Errors are reported through the ErrorReporter, but tokenization
    /// always completes — the lexer never "gives up."
    [[nodiscard]] std::vector<Token> tokenize();

private:
    // -- Character-Level Operations -------------------------------------------
    // These are the building blocks that all scanning routines use.

    /// Look at the current character without consuming it.
    /// Returns '\0' if we've reached the end of the source.
    [[nodiscard]] char peek() const;

    /// Look at the next character (one ahead of current) without consuming.
    /// Returns '\0' if we've reached the end.
    [[nodiscard]] char peekNext() const;

    /// Consume the current character and advance the cursor.
    /// Updates line and column tracking.
    /// Returns the consumed character.
    char advance();

    /// If the current character matches 'expected', consume it and return true.
    /// Otherwise, return false without consuming anything.
    /// Used for two-character operators: '=' then '=' → EqualEqual.
    bool match(char expected);

    /// Check if we've consumed all characters.
    [[nodiscard]] bool isAtEnd() const;

    // -- Scanning Routines ----------------------------------------------------
    // Each routine scans a specific kind of token.

    /// Scan the next token starting at the current position.
    /// This is the main dispatch function — it looks at the current character
    /// and calls the appropriate specialized scanner.
    [[nodiscard]] Token scanToken();

    /// Scan an identifier (variable name, function name) or keyword.
    /// Identifiers start with [a-zA-Z_] and continue with [a-zA-Z0-9_].
    /// After scanning, we check if the identifier is a reserved keyword.
    [[nodiscard]] Token scanIdentifierOrKeyword();

    /// Scan a numeric literal (integer or float).
    /// Starts with a digit. If we encounter a '.' followed by another digit,
    /// it becomes a float. Multiple dots are an error.
    [[nodiscard]] Token scanNumber();

    /// Scan a string literal enclosed in double quotes.
    /// Handles escape sequences: \n, \t, \\, \", \0.
    /// Reports an error for unterminated strings.
    [[nodiscard]] Token scanString();

    /// Scan a character literal enclosed in single quotes.
    /// Handles the same escape sequences as strings.
    /// Reports an error for empty or multi-character char literals.
    [[nodiscard]] Token scanChar();

    // -- Comment Handling -----------------------------------------------------

    /// Skip a single-line comment (everything after // until end of line).
    void skipLineComment();

    /// Skip a multi-line block comment (/* ... */).
    /// Reports an error if the comment is never closed.
    void skipBlockComment();

    // -- Whitespace -----------------------------------------------------------

    /// Skip whitespace characters (space, tab, carriage return, newline).
    /// Updates line/column tracking as it goes.
    void skipWhitespace();

    // -- Helpers --------------------------------------------------------------

    /// Create a SourceLocation for the current cursor position.
    [[nodiscard]] SourceLocation makeLocation() const;

    /// Create a single-character token at the current position and advance.
    [[nodiscard]] Token makeSingleCharToken(TokenType type);

    // -- State ----------------------------------------------------------------

    const SourceFile& sourceFile_;     ///< The source file being tokenized.
    ErrorReporter& reporter_;          ///< Error reporter for diagnostics.
    std::string_view source_;          ///< The raw source text (non-owning view).
    std::size_t current_ = 0;          ///< Current character index in source_.
    std::size_t line_    = 1;          ///< Current line number (1-indexed).
    std::size_t column_  = 1;          ///< Current column number (1-indexed).

    /// Keyword lookup table.
    /// After scanning an identifier, we check this map to see if it's a keyword.
    /// Using unordered_map gives us O(1) average lookup time.
    ///
    /// WHY A STATIC MAP?
    /// Keywords don't change at runtime. Making this static means we build
    /// the hash table once (on first use) and share it across all Lexer instances.
    static const std::unordered_map<std::string_view, TokenType> keywords_;
};

} // namespace Nova

#endif // NOVA_LEXER_LEXER_HPP
