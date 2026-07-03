// ============================================================================
// Nova Compiler — Lexer Implementation
// ============================================================================
// This file contains the complete lexical analysis implementation for Nova.
// Read the Lexer.hpp header first for the design overview.
//
// The main algorithm (tokenize) is a simple loop:
//
//   while (not at end of file) {
//       skip whitespace and comments
//       scan the next token
//       add it to the output vector
//   }
//   append EOF token
//
// Each scanning routine follows the same pattern:
//   1. Record the starting position (for the SourceLocation)
//   2. Consume characters that belong to this token
//   3. Build the lexeme string from the consumed characters
//   4. Return a Token with the appropriate type, lexeme, and location
//
// ERROR RECOVERY:
// The lexer NEVER crashes or throws. If it encounters something it doesn't
// understand (e.g., an '@' character), it:
//   1. Reports an error through the ErrorReporter
//   2. Wraps the bad character in an Unknown token
//   3. Continues scanning from the next character
// This means the Parser always gets a complete token stream, even if the
// source code has errors. This is critical for IDE integration and for
// showing multiple errors at once.
// ============================================================================

#include <Nova/Lexer/Lexer.hpp>
#include <Nova/Utils/SourceFile.hpp>
#include <Nova/Utils/ErrorReporter.hpp>

#include <cctype>    // std::isalpha, std::isdigit, std::isalnum

namespace Nova {

// ============================================================================
// Keyword Table — Static Initialization
// ============================================================================
// This map is built once (when the program starts) and never modified.
// All Lexer instances share the same map.
//
// WHY UNORDERED_MAP?
// We need fast lookups by string. unordered_map uses hashing for O(1) average
// case. A sorted map (std::map) would give O(log n) which is fine for 8 keywords,
// but unordered_map is idiomatic for this use case.
//
// WHY NOT A TRIE?
// A trie would be theoretically optimal for keyword lookup, but with only ~10
// keywords, the hash map is simpler, fast enough, and more maintainable.
// Premature optimization is the root of all evil.
// ============================================================================

const std::unordered_map<std::string_view, TokenType> Lexer::keywords_ = {
    {"let",    TokenType::Let},
    {"if",     TokenType::If},
    {"else",   TokenType::Else},
    {"while",  TokenType::While},
    {"for",    TokenType::For},
    {"func",   TokenType::Func},
    {"return", TokenType::Return},
    {"print",  TokenType::Print},
    {"true",   TokenType::BooleanLiteral},
    {"false",  TokenType::BooleanLiteral},
};

// ============================================================================
// Constructor
// ============================================================================

Lexer::Lexer(const SourceFile& sourceFile, ErrorReporter& reporter)
    : sourceFile_(sourceFile)
    , reporter_(reporter)
    , source_(sourceFile.getSource())
{}

// ============================================================================
// tokenize — The main entry point
// ============================================================================
// Scans the entire source text and returns all tokens.
//
// The loop structure is:
//   1. Skip whitespace (spaces, tabs, newlines)
//   2. Skip comments (// and /* */)
//   3. If still not at end, scan a token
//   4. Repeat until EOF
//
// Note: skipWhitespace() and comment skipping happen BEFORE scanning.
// This means the token's location always points to the first meaningful
// character, not to whitespace before it.
// ============================================================================

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (!isAtEnd()) {
        // Skip whitespace between tokens.
        skipWhitespace();

        // After skipping whitespace, we might be at the end.
        if (isAtEnd()) break;

        // Check for comments. Comments are not tokens — they're discarded.
        // We need to check for comments here (not in scanToken) because
        // comments can appear anywhere whitespace can appear.
        if (peek() == '/') {
            if (peekNext() == '/') {
                skipLineComment();
                continue;     // Go back to the top — there might be more whitespace.
            }
            if (peekNext() == '*') {
                skipBlockComment();
                continue;
            }
            // If it's just '/', fall through to scanToken() which will
            // create a Slash token.
        }

        // Scan the next token and add it to the output.
        tokens.push_back(scanToken());
    }

    // Always end with an EOF token. The Parser uses this as a sentinel
    // to know when to stop. Without it, the Parser would need to check
    // vector bounds on every access.
    tokens.push_back(Token(
        TokenType::Eof,
        "",
        makeLocation()
    ));

    return tokens;
}

// ============================================================================
// Character-Level Operations
// ============================================================================

// peek() — Look at the current character without consuming it.
// Returns '\0' at end-of-file. We chose '\0' because:
//   1. It's falsy in boolean context
//   2. It can't appear in valid source code
//   3. It matches the C string terminator convention
char Lexer::peek() const {
    if (isAtEnd()) return '\0';
    return source_[current_];
}

// peekNext() — Look one character ahead.
// Used for two-character tokens like '==' and '!='.
// Without this, we'd have to advance() and then potentially un-advance(),
// which is messy. Lookahead is cleaner.
char Lexer::peekNext() const {
    if (current_ + 1 >= source_.size()) return '\0';
    return source_[current_ + 1];
}

// advance() — Consume the current character and move forward.
// This is the ONLY place where current_, line_, and column_ are modified.
// Centralizing state updates here prevents bugs where we forget to
// update the line/column counters.
char Lexer::advance() {
    char c = source_[current_];
    ++current_;

    // Update position tracking.
    // '\n' moves us to the next line and resets the column.
    // Everything else just increments the column.
    if (c == '\n') {
        ++line_;
        column_ = 1;
    } else {
        ++column_;
    }

    return c;
}

// match() — Conditional advance. Used for two-character operators.
// Example usage for '==':
//   We see '='. Is the next char also '='?
//   If yes: consume it, return true → EqualEqual.
//   If no:  don't consume, return false → Equal.
bool Lexer::match(char expected) {
    if (isAtEnd()) return false;
    if (source_[current_] != expected) return false;
    advance();
    return true;
}

// isAtEnd() — Have we consumed all characters?
bool Lexer::isAtEnd() const {
    return current_ >= source_.size();
}

// ============================================================================
// scanToken — Main dispatch function
// ============================================================================
// This function looks at the current character and routes to the
// appropriate scanning routine. Think of it as a big switch statement
// that maps characters to token types.
//
// The order of checks matters for readability, not performance:
//   1. Identifiers/keywords (most common in real code)
//   2. Numbers
//   3. Strings
//   4. Characters
//   5. Operators and delimiters
//   6. Unknown (error recovery)
// ============================================================================

Token Lexer::scanToken() {
    char c = peek();

    // --- Identifiers and Keywords ---
    // Identifiers start with a letter or underscore.
    // After scanning the full identifier, we check if it's a keyword.
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        return scanIdentifierOrKeyword();
    }

    // --- Numbers ---
    // Numbers start with a digit. We don't support leading '.' (e.g., .5)
    // because it creates ambiguity with potential future member access syntax.
    if (std::isdigit(static_cast<unsigned char>(c))) {
        return scanNumber();
    }

    // --- String Literals ---
    if (c == '"') {
        return scanString();
    }

    // --- Character Literals ---
    if (c == '\'') {
        return scanChar();
    }

    // --- Operators and Delimiters ---
    // For single-character tokens, we record the location, advance, and return.
    // For potentially-two-character tokens (==, !=, <=, >=, &&, ||),
    // we use match() to check the second character.

    SourceLocation loc = makeLocation();

    switch (c) {
        // Arithmetic operators — always single character.
        case '+': advance(); return Token(TokenType::Plus,         "+",  loc);
        case '-': advance(); return Token(TokenType::Minus,        "-",  loc);
        case '*': advance(); return Token(TokenType::Star,         "*",  loc);
        case '/': advance(); return Token(TokenType::Slash,        "/",  loc);
        case '%': advance(); return Token(TokenType::Percent,      "%",  loc);

        // Assignment / Equality
        // '=' could be '=' (assignment) or '==' (equality comparison).
        case '=':
            advance();
            if (match('=')) return Token(TokenType::EqualEqual,    "==", loc);
            return Token(TokenType::Equal,                         "=",  loc);

        // Negation / Not-Equal
        // '!' could be '!' (logical NOT) or '!=' (not equal).
        case '!':
            advance();
            if (match('=')) return Token(TokenType::BangEqual,     "!=", loc);
            return Token(TokenType::Bang,                          "!",  loc);

        // Less / Less-Equal
        case '<':
            advance();
            if (match('=')) return Token(TokenType::LessEqual,     "<=", loc);
            return Token(TokenType::Less,                          "<",  loc);

        // Greater / Greater-Equal
        case '>':
            advance();
            if (match('=')) return Token(TokenType::GreaterEqual,  ">=", loc);
            return Token(TokenType::Greater,                       ">",  loc);

        // Logical AND — requires two '&' characters.
        // A single '&' is not a valid Nova operator (we don't have bitwise ops).
        case '&':
            advance();
            if (match('&')) return Token(TokenType::AmpAmp,        "&&", loc);
            // Single '&' is not valid in Nova.
            reporter_.reportError(loc, "unexpected character '&', did you mean '&&'?");
            return Token(TokenType::Unknown, "&", loc);

        // Logical OR — requires two '|' characters.
        case '|':
            advance();
            if (match('|')) return Token(TokenType::PipePipe,      "||", loc);
            reporter_.reportError(loc, "unexpected character '|', did you mean '||'?");
            return Token(TokenType::Unknown, "|", loc);

        // Delimiters — always single character.
        case '(': advance(); return Token(TokenType::LeftParen,    "(",  loc);
        case ')': advance(); return Token(TokenType::RightParen,   ")",  loc);
        case '{': advance(); return Token(TokenType::LeftBrace,    "{",  loc);
        case '}': advance(); return Token(TokenType::RightBrace,   "}",  loc);
        case '[': advance(); return Token(TokenType::LeftBracket,  "[",  loc);
        case ']': advance(); return Token(TokenType::RightBracket, "]",  loc);
        case ';': advance(); return Token(TokenType::Semicolon,    ";",  loc);
        case ',': advance(); return Token(TokenType::Comma,        ",",  loc);

        // Unknown character — error recovery.
        default: {
            advance();
            std::string msg = "unexpected character '";
            msg += c;
            msg += "'";
            reporter_.reportError(loc, msg);
            return Token(TokenType::Unknown, std::string(1, c), loc);
        }
    }
}

// ============================================================================
// scanIdentifierOrKeyword
// ============================================================================
// Scans a sequence of letters, digits, and underscores.
// After scanning, checks the keyword table to see if this identifier
// is actually a reserved keyword.
//
// Examples:
//   "myVar"  → Identifier("myVar")
//   "let"    → Let("let")
//   "true"   → BooleanLiteral("true")
//   "_count" → Identifier("_count")
//
// ALGORITHM:
//   1. Record start position
//   2. Advance while current char is alphanumeric or underscore
//   3. Extract the lexeme substring
//   4. Look up in keyword table → keyword type or Identifier
// ============================================================================

Token Lexer::scanIdentifierOrKeyword() {
    SourceLocation loc = makeLocation();
    std::size_t start = current_;

    // Consume all alphanumeric characters and underscores.
    // The first character is guaranteed to be a letter or underscore
    // (checked by the caller in scanToken).
    while (!isAtEnd() &&
           (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')) {
        advance();
    }

    // Extract the lexeme from the source text.
    std::string_view lexeme = source_.substr(start, current_ - start);

    // Check if this identifier is a reserved keyword.
    // unordered_map::find is O(1) average case.
    auto it = keywords_.find(lexeme);
    if (it != keywords_.end()) {
        // It's a keyword (or true/false).
        return Token(it->second, std::string(lexeme), loc);
    }

    // It's a regular identifier.
    return Token(TokenType::Identifier, std::string(lexeme), loc);
}

// ============================================================================
// scanNumber
// ============================================================================
// Scans an integer or floating-point literal.
//
// Grammar:
//   integer → digit+
//   float   → digit+ '.' digit+
//
// Examples:
//   "42"     → IntegerLiteral("42")
//   "3.14"   → FloatLiteral("3.14")
//   "100"    → IntegerLiteral("100")
//   "3.14.5" → Error! (multiple decimal points)
//
// ALGORITHM:
//   1. Consume digits (the integer part)
//   2. If we see a '.' followed by a digit, switch to float mode
//   3. Consume digits (the fractional part)
//   4. If we see another '.', report an error
//
// WHY CHECK peekNext() AFTER '.'?
// Without it, "42." at end-of-file would try to read past the end.
// Also, in future phases, "obj.method" should NOT be parsed as a float.
// ============================================================================

Token Lexer::scanNumber() {
    SourceLocation loc = makeLocation();
    std::size_t start = current_;
    bool isFloat = false;

    // Phase 1: Consume the integer part (required).
    while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }

    // Phase 2: Check for a decimal point.
    // A '.' makes this a float ONLY if followed by a digit.
    // This prevents "42." from being a valid float and avoids
    // conflicts with future member access syntax like "obj.field".
    if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peekNext()))) {
        isFloat = true;
        advance(); // Consume the '.'

        // Phase 3: Consume the fractional part (required after '.').
        while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
            advance();
        }

        // Phase 4: Check for a second decimal point (error).
        if (peek() == '.') {
            SourceLocation dotLoc = makeLocation();
            reporter_.reportError(dotLoc, "invalid numeric literal: multiple decimal points");
            // Error recovery: consume the bad dot and any trailing digits.
            advance();
            while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
                advance();
            }
        }
    }

    std::string_view lexeme = source_.substr(start, current_ - start);
    TokenType type = isFloat ? TokenType::FloatLiteral : TokenType::IntegerLiteral;
    return Token(type, std::string(lexeme), loc);
}

// ============================================================================
// scanString
// ============================================================================
// Scans a string literal enclosed in double quotes.
//
// Grammar:
//   string → '"' (char | escape)* '"'
//   escape → '\n' | '\t' | '\\' | '\"' | '\0'
//
// Examples:
//   "hello"          → StringLiteral("hello")
//   "line1\nline2"   → StringLiteral("line1\nline2")
//   "unterminated     → Error! + StringLiteral("unterminated")
//
// IMPORTANT DISTINCTION:
// The lexeme stores the raw source text INCLUDING the quotes.
// The actual string value (with escapes processed) will be computed
// later by the interpreter/evaluator. The lexer's job is just to
// identify the token boundaries correctly.
//
// ERROR RECOVERY:
// If a string is never closed (we hit EOF or a newline), we:
//   1. Report an error
//   2. Return the partial string as a StringLiteral token
//   3. Continue lexing from the current position
// This way, subsequent tokens after the unterminated string are still parsed.
// ============================================================================

Token Lexer::scanString() {
    SourceLocation loc = makeLocation();
    std::size_t start = current_;

    advance(); // Consume the opening '"'

    while (!isAtEnd() && peek() != '"') {
        // Newlines inside strings are not allowed (use \n instead).
        // This catches the common mistake of forgetting to close a string.
        if (peek() == '\n') {
            reporter_.reportError(loc, "unterminated string literal", current_ - start);
            break;
        }

        // Handle escape sequences.
        // When we see '\', we consume both the backslash and the next character.
        // We don't process the escape here — that's the interpreter's job.
        // We just need to make sure we don't mistake '\"' for the closing quote.
        if (peek() == '\\') {
            advance(); // Consume the '\'
            if (!isAtEnd()) {
                char escaped = peek();
                // Validate the escape character.
                if (escaped != 'n' && escaped != 't' && escaped != '\\' &&
                    escaped != '"' && escaped != '0' && escaped != 'r') {
                    SourceLocation escapeLoc = makeLocation();
                    std::string msg = "unknown escape sequence '\\";
                    msg += escaped;
                    msg += "'";
                    reporter_.reportWarning(escapeLoc, msg);
                }
                advance(); // Consume the escaped character.
            }
            continue;
        }

        advance();
    }

    // Consume the closing '"' (if present).
    if (!isAtEnd() && peek() == '"') {
        advance();
    } else {
        // We reached EOF without finding the closing quote.
        reporter_.reportError(loc, "unterminated string literal", current_ - start);
    }

    std::string_view lexeme = source_.substr(start, current_ - start);
    return Token(TokenType::StringLiteral, std::string(lexeme), loc);
}

// ============================================================================
// scanChar
// ============================================================================
// Scans a character literal enclosed in single quotes.
//
// Grammar:
//   char_lit → '\'' (char | escape) '\''
//
// Examples:
//   'a'  → CharLiteral("'a'")
//   '\n' → CharLiteral("'\n'")
//   ''   → Error! (empty character literal)
//   'ab' → Error! (multi-character literal)
//
// Character literals follow the same escape rules as strings.
// ============================================================================

Token Lexer::scanChar() {
    SourceLocation loc = makeLocation();
    std::size_t start = current_;

    advance(); // Consume the opening '\''

    // Check for empty character literal.
    if (!isAtEnd() && peek() == '\'') {
        advance(); // Consume the closing '\''
        reporter_.reportError(loc, "empty character literal", 2);
        return Token(TokenType::CharLiteral, "''", loc);
    }

    // Scan exactly one character (or one escape sequence).
    if (!isAtEnd()) {
        if (peek() == '\\') {
            advance(); // Consume '\'
            if (!isAtEnd()) {
                advance(); // Consume the escaped character
            }
        } else {
            advance(); // Consume the character
        }
    }

    // Expect the closing single quote.
    if (!isAtEnd() && peek() == '\'') {
        advance();
    } else {
        // Either we hit EOF, or there are extra characters before the closing quote.
        // Try to recover by consuming until we find '\'' or end of line.
        while (!isAtEnd() && peek() != '\'' && peek() != '\n') {
            advance();
        }
        if (!isAtEnd() && peek() == '\'') {
            advance();
            reporter_.reportError(loc, "multi-character character literal", current_ - start);
        } else {
            reporter_.reportError(loc, "unterminated character literal", current_ - start);
        }
    }

    std::string_view lexeme = source_.substr(start, current_ - start);
    return Token(TokenType::CharLiteral, std::string(lexeme), loc);
}

// ============================================================================
// skipLineComment
// ============================================================================
// Consumes all characters from '//' to the end of the line.
// The newline itself is NOT consumed — it will be handled by skipWhitespace()
// on the next iteration, which correctly updates line/column tracking.
//
// Comments are discarded entirely. They don't produce tokens.
// ============================================================================

void Lexer::skipLineComment() {
    // Consume the '//' prefix.
    advance(); // '/'
    advance(); // '/'

    // Consume everything until end of line or end of file.
    while (!isAtEnd() && peek() != '\n') {
        advance();
    }
    // Don't consume the '\n' — let skipWhitespace handle it.
}

// ============================================================================
// skipBlockComment
// ============================================================================
// Consumes all characters from '/*' to '*/'.
// Reports an error if the comment is never closed (EOF before '*/').
//
// Note: We do NOT support nested block comments (/* /* */ */ is an error).
// This matches C, C++, Java, and most mainstream languages. Nested comments
// add complexity and are rarely needed.
// ============================================================================

void Lexer::skipBlockComment() {
    SourceLocation loc = makeLocation();

    // Consume the '/*' prefix.
    advance(); // '/'
    advance(); // '*'

    // Scan until we find '*/' or hit end of file.
    while (!isAtEnd()) {
        if (peek() == '*' && peekNext() == '/') {
            advance(); // '*'
            advance(); // '/'
            return;    // Comment successfully closed.
        }
        advance();
    }

    // If we get here, we hit EOF without finding '*/'.
    reporter_.reportError(loc, "unterminated block comment");
}

// ============================================================================
// skipWhitespace
// ============================================================================
// Consumes spaces, tabs, carriage returns, and newlines.
// The advance() function handles line/column tracking automatically.
//
// We check for '\r' (carriage return) because Windows uses \r\n line endings.
// If we didn't skip '\r', it would be treated as an unknown character.
// ============================================================================

void Lexer::skipWhitespace() {
    while (!isAtEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            advance();
        } else {
            break;
        }
    }
}

// ============================================================================
// Helper functions
// ============================================================================

SourceLocation Lexer::makeLocation() const {
    return SourceLocation{
        .filename = sourceFile_.getFilename(),
        .line     = line_,
        .column   = column_
    };
}

Token Lexer::makeSingleCharToken(TokenType type) {
    SourceLocation loc = makeLocation();
    std::string lexeme(1, peek());
    advance();
    return Token(type, std::move(lexeme), loc);
}

} // namespace Nova
