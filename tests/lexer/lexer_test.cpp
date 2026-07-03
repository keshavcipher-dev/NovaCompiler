// ============================================================================
// Nova Compiler — Lexer Unit Tests
// ============================================================================
// A lightweight, zero-dependency test framework built into a single file.
//
// WHY A CUSTOM TEST RUNNER?
// 1. Zero external dependencies — no GoogleTest, Catch2, or Boost.Test to install
// 2. The test runner itself is a learning exercise in C++ (macros, lambdas, colors)
// 3. It's simple enough to understand in 30 seconds
// 4. We can migrate to GoogleTest later if the project grows
//
// HOW IT WORKS:
// - TEST(name) defines a test function. Tests are registered automatically.
// - ASSERT_EQ(a, b) checks that a == b. On failure, it prints the file, line,
//   expected value, and actual value.
// - ASSERT_TRUE(expr) checks that expr is true.
// - At the end, main() runs all tests and prints a summary.
//
// EXIT CODE: 0 if all tests pass, 1 if any test fails.
// ============================================================================

#include <Nova/Lexer/Lexer.hpp>
#include <Nova/Lexer/Token.hpp>
#include <Nova/Utils/SourceFile.hpp>
#include <Nova/Utils/ErrorReporter.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <sstream>

// ============================================================================
// Minimal Test Framework
// ============================================================================

namespace {

// ANSI Colors
constexpr const char* kReset  = "\033[0m";
constexpr const char* kRed    = "\033[1;31m";
constexpr const char* kGreen  = "\033[1;32m";
constexpr const char* kYellow = "\033[1;33m";
constexpr const char* kBold   = "\033[1m";

struct TestCase {
    std::string name;
    std::function<bool()> func;
};

// Global test registry. Each TEST() macro adds to this vector.
std::vector<TestCase>& getTests() {
    static std::vector<TestCase> tests;
    return tests;
}

struct TestRegistrar {
    TestRegistrar(const std::string& name, std::function<bool()> func) {
        getTests().push_back({name, std::move(func)});
    }
};


#define TEST(name)                                                       \
    bool test_##name();                                                  \
    static TestRegistrar registrar_##name(#name, test_##name);           \
    bool test_##name()

#define ASSERT_EQ(expected, actual)                                      \
    do {                                                                 \
        auto _expected = (expected);                                     \
        auto _actual = (actual);                                         \
        if (_expected != _actual) {                                      \
            std::cerr << kRed << "  FAIL: " << kReset                    \
                      << __FILE__ << ":" << __LINE__ << "\n"             \
                      << "    Expected: " << kGreen << _expected         \
                      << kReset << "\n"                                  \
                      << "    Actual:   " << kRed << _actual             \
                      << kReset << "\n";                                 \
            return false;                                                \
        }                                                                \
    } while (0)

#define ASSERT_TRUE(expr)                                                \
    do {                                                                 \
        if (!(expr)) {                                                   \
            std::cerr << kRed << "  FAIL: " << kReset                    \
                      << __FILE__ << ":" << __LINE__ << "\n"             \
                      << "    Expression is false: " << #expr << "\n";   \
            return false;                                                \
        }                                                                \
    } while (0)

// Helper: tokenize a string and return the token vector.
std::vector<Nova::Token> tokenize(const std::string& source) {
    auto file = Nova::SourceFile::fromString("<test>", source);
    Nova::ErrorReporter reporter(file);
    Nova::Lexer lexer(file, reporter);
    return lexer.tokenize();
}

// Helper: tokenize and check if errors were reported.
struct LexResult {
    std::vector<Nova::Token> tokens;
    std::size_t errorCount;
};

LexResult tokenizeWithErrors(const std::string& source) {
    auto file = Nova::SourceFile::fromString("<test>", source);
    Nova::ErrorReporter reporter(file);
    Nova::Lexer lexer(file, reporter);
    auto tokens = lexer.tokenize();
    return {std::move(tokens), reporter.getErrorCount()};
}

} // anonymous namespace

// ============================================================================
// Test Cases
// ============================================================================

// ---------- Keywords ---------------------------------------------------------

TEST(KeywordLet) {
    auto tokens = tokenize("let");
    ASSERT_EQ(2u, tokens.size()); // let + EOF
    ASSERT_EQ(Nova::TokenType::Let, tokens[0].type);
    ASSERT_EQ(std::string("let"), tokens[0].lexeme);
    return true;
}

TEST(KeywordIf) {
    auto tokens = tokenize("if");
    ASSERT_EQ(Nova::TokenType::If, tokens[0].type);
    return true;
}

TEST(KeywordElse) {
    auto tokens = tokenize("else");
    ASSERT_EQ(Nova::TokenType::Else, tokens[0].type);
    return true;
}

TEST(KeywordWhile) {
    auto tokens = tokenize("while");
    ASSERT_EQ(Nova::TokenType::While, tokens[0].type);
    return true;
}

TEST(KeywordFor) {
    auto tokens = tokenize("for");
    ASSERT_EQ(Nova::TokenType::For, tokens[0].type);
    return true;
}

TEST(KeywordFunc) {
    auto tokens = tokenize("func");
    ASSERT_EQ(Nova::TokenType::Func, tokens[0].type);
    return true;
}

TEST(KeywordReturn) {
    auto tokens = tokenize("return");
    ASSERT_EQ(Nova::TokenType::Return, tokens[0].type);
    return true;
}

TEST(KeywordPrint) {
    auto tokens = tokenize("print");
    ASSERT_EQ(Nova::TokenType::Print, tokens[0].type);
    return true;
}

TEST(BooleanTrue) {
    auto tokens = tokenize("true");
    ASSERT_EQ(Nova::TokenType::BooleanLiteral, tokens[0].type);
    ASSERT_EQ(std::string("true"), tokens[0].lexeme);
    return true;
}

TEST(BooleanFalse) {
    auto tokens = tokenize("false");
    ASSERT_EQ(Nova::TokenType::BooleanLiteral, tokens[0].type);
    ASSERT_EQ(std::string("false"), tokens[0].lexeme);
    return true;
}

// ---------- Identifiers ------------------------------------------------------

TEST(SimpleIdentifier) {
    auto tokens = tokenize("myVar");
    ASSERT_EQ(Nova::TokenType::Identifier, tokens[0].type);
    ASSERT_EQ(std::string("myVar"), tokens[0].lexeme);
    return true;
}

TEST(UnderscoreIdentifier) {
    auto tokens = tokenize("_count");
    ASSERT_EQ(Nova::TokenType::Identifier, tokens[0].type);
    ASSERT_EQ(std::string("_count"), tokens[0].lexeme);
    return true;
}

TEST(IdentifierWithDigits) {
    auto tokens = tokenize("var123");
    ASSERT_EQ(Nova::TokenType::Identifier, tokens[0].type);
    ASSERT_EQ(std::string("var123"), tokens[0].lexeme);
    return true;
}

// ---------- Integer Literals -------------------------------------------------

TEST(IntegerLiteral) {
    auto tokens = tokenize("42");
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[0].type);
    ASSERT_EQ(std::string("42"), tokens[0].lexeme);
    return true;
}

TEST(IntegerZero) {
    auto tokens = tokenize("0");
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[0].type);
    ASSERT_EQ(std::string("0"), tokens[0].lexeme);
    return true;
}

TEST(LargeInteger) {
    auto tokens = tokenize("999999");
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[0].type);
    ASSERT_EQ(std::string("999999"), tokens[0].lexeme);
    return true;
}

// ---------- Float Literals ---------------------------------------------------

TEST(FloatLiteral) {
    auto tokens = tokenize("3.14");
    ASSERT_EQ(Nova::TokenType::FloatLiteral, tokens[0].type);
    ASSERT_EQ(std::string("3.14"), tokens[0].lexeme);
    return true;
}

TEST(FloatZeroPointFive) {
    auto tokens = tokenize("0.5");
    ASSERT_EQ(Nova::TokenType::FloatLiteral, tokens[0].type);
    return true;
}

// ---------- String Literals --------------------------------------------------

TEST(SimpleString) {
    auto tokens = tokenize("\"hello\"");
    ASSERT_EQ(Nova::TokenType::StringLiteral, tokens[0].type);
    ASSERT_EQ(std::string("\"hello\""), tokens[0].lexeme);
    return true;
}

TEST(StringWithEscape) {
    auto tokens = tokenize("\"line1\\nline2\"");
    ASSERT_EQ(Nova::TokenType::StringLiteral, tokens[0].type);
    return true;
}

TEST(EmptyString) {
    auto tokens = tokenize("\"\"");
    ASSERT_EQ(Nova::TokenType::StringLiteral, tokens[0].type);
    ASSERT_EQ(std::string("\"\""), tokens[0].lexeme);
    return true;
}

// ---------- Character Literals -----------------------------------------------

TEST(SimpleChar) {
    auto tokens = tokenize("'a'");
    ASSERT_EQ(Nova::TokenType::CharLiteral, tokens[0].type);
    ASSERT_EQ(std::string("'a'"), tokens[0].lexeme);
    return true;
}

TEST(EscapedChar) {
    auto tokens = tokenize("'\\n'");
    ASSERT_EQ(Nova::TokenType::CharLiteral, tokens[0].type);
    return true;
}

// ---------- Operators --------------------------------------------------------

TEST(ArithmeticOperators) {
    auto tokens = tokenize("+ - * / %");
    ASSERT_EQ(Nova::TokenType::Plus,    tokens[0].type);
    ASSERT_EQ(Nova::TokenType::Minus,   tokens[1].type);
    ASSERT_EQ(Nova::TokenType::Star,    tokens[2].type);
    ASSERT_EQ(Nova::TokenType::Slash,   tokens[3].type);
    ASSERT_EQ(Nova::TokenType::Percent, tokens[4].type);
    return true;
}

TEST(ComparisonOperators) {
    auto tokens = tokenize("== != < > <= >=");
    ASSERT_EQ(Nova::TokenType::EqualEqual,    tokens[0].type);
    ASSERT_EQ(Nova::TokenType::BangEqual,     tokens[1].type);
    ASSERT_EQ(Nova::TokenType::Less,          tokens[2].type);
    ASSERT_EQ(Nova::TokenType::Greater,       tokens[3].type);
    ASSERT_EQ(Nova::TokenType::LessEqual,     tokens[4].type);
    ASSERT_EQ(Nova::TokenType::GreaterEqual,  tokens[5].type);
    return true;
}

TEST(LogicalOperators) {
    auto tokens = tokenize("&& || !");
    ASSERT_EQ(Nova::TokenType::AmpAmp,   tokens[0].type);
    ASSERT_EQ(Nova::TokenType::PipePipe, tokens[1].type);
    ASSERT_EQ(Nova::TokenType::Bang,     tokens[2].type);
    return true;
}

TEST(AssignmentOperator) {
    auto tokens = tokenize("=");
    ASSERT_EQ(Nova::TokenType::Equal, tokens[0].type);
    return true;
}

// ---------- Delimiters -------------------------------------------------------

TEST(Delimiters) {
    auto tokens = tokenize("( ) { } [ ] ; ,");
    ASSERT_EQ(Nova::TokenType::LeftParen,    tokens[0].type);
    ASSERT_EQ(Nova::TokenType::RightParen,   tokens[1].type);
    ASSERT_EQ(Nova::TokenType::LeftBrace,    tokens[2].type);
    ASSERT_EQ(Nova::TokenType::RightBrace,   tokens[3].type);
    ASSERT_EQ(Nova::TokenType::LeftBracket,  tokens[4].type);
    ASSERT_EQ(Nova::TokenType::RightBracket, tokens[5].type);
    ASSERT_EQ(Nova::TokenType::Semicolon,    tokens[6].type);
    ASSERT_EQ(Nova::TokenType::Comma,        tokens[7].type);
    return true;
}

// ---------- Comments ---------------------------------------------------------

TEST(LineComment) {
    auto tokens = tokenize("42 // this is a comment\n55");
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[0].type);
    ASSERT_EQ(std::string("42"), tokens[0].lexeme);
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[1].type);
    ASSERT_EQ(std::string("55"), tokens[1].lexeme);
    return true;
}

TEST(BlockComment) {
    auto tokens = tokenize("42 /* block comment */ 55");
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[0].type);
    ASSERT_EQ(std::string("42"), tokens[0].lexeme);
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[1].type);
    ASSERT_EQ(std::string("55"), tokens[1].lexeme);
    return true;
}

TEST(MultiLineBlockComment) {
    auto tokens = tokenize("10 /* line 1\nline 2\nline 3 */ 20");
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[0].type);
    ASSERT_EQ(std::string("10"), tokens[0].lexeme);
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[1].type);
    ASSERT_EQ(std::string("20"), tokens[1].lexeme);
    return true;
}

// ---------- Source Locations --------------------------------------------------

TEST(LocationTracking) {
    auto tokens = tokenize("let x = 42;");
    // "let" starts at column 1
    ASSERT_EQ(1u, tokens[0].location.line);
    ASSERT_EQ(1u, tokens[0].location.column);
    // "x" starts at column 5
    ASSERT_EQ(1u, tokens[1].location.line);
    ASSERT_EQ(5u, tokens[1].location.column);
    // "=" starts at column 7
    ASSERT_EQ(1u, tokens[2].location.line);
    ASSERT_EQ(7u, tokens[2].location.column);
    // "42" starts at column 9
    ASSERT_EQ(1u, tokens[3].location.line);
    ASSERT_EQ(9u, tokens[3].location.column);
    // ";" starts at column 11
    ASSERT_EQ(1u, tokens[4].location.line);
    ASSERT_EQ(11u, tokens[4].location.column);
    return true;
}

TEST(MultiLineLocation) {
    auto tokens = tokenize("let x = 5;\nlet y = 10;");
    // Second "let" is on line 2, column 1.
    ASSERT_EQ(2u, tokens[5].location.line);
    ASSERT_EQ(1u, tokens[5].location.column);
    return true;
}

// ---------- Complete Statements ----------------------------------------------

TEST(VariableDeclaration) {
    auto tokens = tokenize("let age = 20;");
    ASSERT_EQ(Nova::TokenType::Let,            tokens[0].type);
    ASSERT_EQ(Nova::TokenType::Identifier,     tokens[1].type);
    ASSERT_EQ(std::string("age"),              tokens[1].lexeme);
    ASSERT_EQ(Nova::TokenType::Equal,          tokens[2].type);
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[3].type);
    ASSERT_EQ(std::string("20"),               tokens[3].lexeme);
    ASSERT_EQ(Nova::TokenType::Semicolon,      tokens[4].type);
    ASSERT_EQ(Nova::TokenType::Eof,            tokens[5].type);
    return true;
}

TEST(FunctionDeclaration) {
    auto tokens = tokenize("func add(a, b) { return a + b; }");
    ASSERT_EQ(Nova::TokenType::Func,       tokens[0].type);
    ASSERT_EQ(Nova::TokenType::Identifier, tokens[1].type);
    ASSERT_EQ(std::string("add"),          tokens[1].lexeme);
    ASSERT_EQ(Nova::TokenType::LeftParen,  tokens[2].type);
    ASSERT_EQ(Nova::TokenType::Identifier, tokens[3].type);
    ASSERT_EQ(Nova::TokenType::Comma,      tokens[4].type);
    ASSERT_EQ(Nova::TokenType::Identifier, tokens[5].type);
    ASSERT_EQ(Nova::TokenType::RightParen, tokens[6].type);
    ASSERT_EQ(Nova::TokenType::LeftBrace,  tokens[7].type);
    ASSERT_EQ(Nova::TokenType::Return,     tokens[8].type);
    return true;
}

TEST(IfElseStatement) {
    auto tokens = tokenize("if (x > 10) { print(x); } else { print(0); }");
    ASSERT_EQ(Nova::TokenType::If,        tokens[0].type);
    ASSERT_EQ(Nova::TokenType::LeftParen, tokens[1].type);
    ASSERT_EQ(Nova::TokenType::Identifier, tokens[2].type);
    ASSERT_EQ(Nova::TokenType::Greater,   tokens[3].type);
    return true;
}

TEST(ArrayLiteral) {
    auto tokens = tokenize("let arr = [1, 2, 3];");
    ASSERT_EQ(Nova::TokenType::Let,          tokens[0].type);
    ASSERT_EQ(Nova::TokenType::Identifier,   tokens[1].type);
    ASSERT_EQ(Nova::TokenType::Equal,        tokens[2].type);
    ASSERT_EQ(Nova::TokenType::LeftBracket,  tokens[3].type);
    ASSERT_EQ(Nova::TokenType::IntegerLiteral, tokens[4].type);
    ASSERT_EQ(Nova::TokenType::Comma,        tokens[5].type);
    return true;
}

// ---------- Edge Cases -------------------------------------------------------

TEST(EmptySource) {
    auto tokens = tokenize("");
    ASSERT_EQ(1u, tokens.size());
    ASSERT_EQ(Nova::TokenType::Eof, tokens[0].type);
    return true;
}

TEST(OnlyWhitespace) {
    auto tokens = tokenize("   \t\n  \n  ");
    ASSERT_EQ(1u, tokens.size());
    ASSERT_EQ(Nova::TokenType::Eof, tokens[0].type);
    return true;
}

TEST(OnlyComments) {
    auto tokens = tokenize("// comment\n/* block */");
    ASSERT_EQ(1u, tokens.size());
    ASSERT_EQ(Nova::TokenType::Eof, tokens[0].type);
    return true;
}

// ---------- Error Cases ------------------------------------------------------

TEST(UnknownCharacter) {
    auto [tokens, errors] = tokenizeWithErrors("@");
    ASSERT_EQ(Nova::TokenType::Unknown, tokens[0].type);
    ASSERT_TRUE(errors > 0);
    return true;
}

TEST(UnterminatedString) {
    auto [tokens, errors] = tokenizeWithErrors("\"hello");
    ASSERT_EQ(Nova::TokenType::StringLiteral, tokens[0].type);
    ASSERT_TRUE(errors > 0);
    return true;
}

TEST(UnterminatedBlockComment) {
    auto [tokens, errors] = tokenizeWithErrors("/* never closed");
    ASSERT_TRUE(errors > 0);
    return true;
}

TEST(SingleAmpersand) {
    auto [tokens, errors] = tokenizeWithErrors("&");
    ASSERT_EQ(Nova::TokenType::Unknown, tokens[0].type);
    ASSERT_TRUE(errors > 0);
    return true;
}

TEST(SinglePipe) {
    auto [tokens, errors] = tokenizeWithErrors("|");
    ASSERT_EQ(Nova::TokenType::Unknown, tokens[0].type);
    ASSERT_TRUE(errors > 0);
    return true;
}

// ---------- EOF Token --------------------------------------------------------

TEST(AlwaysEndsWithEof) {
    auto tokens = tokenize("42");
    ASSERT_EQ(Nova::TokenType::Eof, tokens.back().type);

    tokens = tokenize("");
    ASSERT_EQ(Nova::TokenType::Eof, tokens.back().type);

    tokens = tokenize("let x = 5;");
    ASSERT_EQ(Nova::TokenType::Eof, tokens.back().type);
    return true;
}

// ============================================================================
// Main — Test Runner
// ============================================================================

int main() {
    std::cout << kBold << kYellow
              << "╔══════════════════════════════════════╗\n"
              << "║       Nova Lexer — Test Suite        ║\n"
              << "╚══════════════════════════════════════╝\n"
              << kReset << "\n";

    int passed = 0;
    int failed = 0;
    const auto& tests = getTests();

    for (const auto& test : tests) {
        // Redirect stderr to suppress error reporter output during tests.
        // (Error messages from intentional error tests clutter the output.)
        std::cerr.setstate(std::ios_base::failbit);
        bool result = test.func();
        std::cerr.clear();

        if (result) {
            std::cout << kGreen << "  ✓ " << kReset << test.name << "\n";
            ++passed;
        } else {
            std::cout << kRed << "  ✗ " << kReset << test.name << "\n";
            ++failed;
        }
    }

    std::cout << "\n" << kBold << "Results: " << kReset
              << kGreen << passed << " passed" << kReset << ", ";

    if (failed > 0) {
        std::cout << kRed << failed << " failed" << kReset << "\n";
    } else {
        std::cout << "0 failed\n";
    }

    std::cout << "Total:   " << tests.size() << " tests\n\n";

    if (failed > 0) {
        std::cout << kRed << kBold << "SOME TESTS FAILED" << kReset << "\n";
        return 1;
    }

    std::cout << kGreen << kBold << "ALL TESTS PASSED" << kReset << "\n";
    return 0;
}
