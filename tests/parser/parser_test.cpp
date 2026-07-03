// ============================================================================
// Nova Compiler — Parser Unit Tests
// ============================================================================
// Verifies operator precedence, grouping, associativity, structural
// statements, and syntax error recovery using the ASTPrinter.
// ============================================================================

#include <Nova/Lexer/Lexer.hpp>
#include <Nova/Parser/Parser.hpp>
#include <Nova/AST/ASTPrinter.hpp>
#include <Nova/Utils/SourceFile.hpp>
#include <Nova/Utils/ErrorReporter.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <functional>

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

// Helper: parse source string and print the AST representation of the statements.
std::string parseAndPrint(const std::string& source) {
    auto file = Nova::SourceFile::fromString("<test>", source);
    Nova::ErrorReporter reporter(file);
    
    Nova::Lexer lexer(file, reporter);
    auto tokens = lexer.tokenize();
    if (reporter.hasErrors()) return "LEX_ERROR";
    
    Nova::Parser parser(std::move(tokens), reporter);
    auto ast = parser.parse();
    if (reporter.hasErrors()) return "PARSE_ERROR";
    
    std::string output;
    Nova::ASTPrinter printer;
    for (const auto& stmt : ast) {
        if (stmt) {
            if (!output.empty()) output += " ";
            output += printer.print(*stmt);
        }
    }
    return output;
}

// Helper: parse source string and count errors
std::size_t parseErrorCount(const std::string& source) {
    auto file = Nova::SourceFile::fromString("<test>", source);
    Nova::ErrorReporter reporter(file);
    
    Nova::Lexer lexer(file, reporter);
    auto tokens = lexer.tokenize();
    
    Nova::Parser parser(std::move(tokens), reporter);
    (void)parser.parse();
    
    return reporter.getErrorCount();
}

} // anonymous namespace

// ============================================================================
// Test Cases
// ============================================================================

// ---------- Expressions & Precedence ----------------------------------------

TEST(PrecedenceAddMultiply) {
    ASSERT_EQ("(+ 1 (* 2 3))", parseAndPrint("1 + 2 * 3;"));
    ASSERT_EQ("(+ (* 1 2) 3)", parseAndPrint("1 * 2 + 3;"));
    return true;
}

TEST(PrecedenceUnaryOperators) {
    ASSERT_EQ("(-(!a))", parseAndPrint("-!a;"));
    ASSERT_EQ("(+ (-a) b)", parseAndPrint("-a + b;"));
    return true;
}

TEST(PrecedenceLogicalAndComparison) {
    ASSERT_EQ("(&& (== a b) (!c))", parseAndPrint("a == b && !c;"));
    ASSERT_EQ("(|| (&& a b) c)", parseAndPrint("a && b || c;"));
    return true;
}

TEST(PrecedenceGroupedExpressions) {
    ASSERT_EQ("(* (+ 1 2) 3)", parseAndPrint("(1 + 2) * 3;"));
    return true;
}

TEST(AssignmentRightAssociativity) {
    // a = b = c = 5 -> (a = (b = (c = 5)))
    ASSERT_EQ("(= a (= b (= c 5)))", parseAndPrint("a = b = c = 5;"));
    return true;
}

// ---------- Variable Declarations --------------------------------------------

TEST(ParseLetDeclaration) {
    ASSERT_EQ("(let x 10)", parseAndPrint("let x = 10;"));
    ASSERT_EQ("(let s string)", parseAndPrint("let s = \"string\";"));
    return true;
}

// ---------- Control Flow Statements ------------------------------------------

TEST(ParseBlockStatement) {
    ASSERT_EQ("(block (let x 10) (let y 20))", parseAndPrint("{ let x = 10; let y = 20; }"));
    return true;
}

TEST(ParseIfStatement) {
    ASSERT_EQ("(if x (block (print y)))", parseAndPrint("if (x) { print(y); }"));
    return true;
}

TEST(ParseIfElseStatement) {
    ASSERT_EQ("(if x (block (print y)) (block (print z)))", 
              parseAndPrint("if (x) { print(y); } else { print(z); }"));
    return true;
}

TEST(ParseWhileStatement) {
    ASSERT_EQ("(while (< i 5) (block (= i (+ i 1))))", 
              parseAndPrint("while (i < 5) { i = i + 1; }"));
    return true;
}

TEST(ParseForStatement) {
    ASSERT_EQ("(for (let i 0) (< i 5) (= i (+ i 1)) (block (print i)))",
              parseAndPrint("for (let i = 0; i < 5; i = i + 1) { print(i); }"));
    return true;
}

// ---------- Functions & Call Expressions -------------------------------------

TEST(ParseFunctionDeclaration) {
    ASSERT_EQ("(func add (a b) (block (return (+ a b))))",
              parseAndPrint("func add(a, b) { return a + b; }"));
    return true;
}

TEST(ParseCallExpression) {
    ASSERT_EQ("(call add 2 3)", parseAndPrint("add(2, 3);"));
    ASSERT_EQ("(call getArray)", parseAndPrint("getArray();"));
    return true;
}

// ---------- Arrays & Indexing -----------------------------------------------

TEST(ParseArrayLiteral) {
    ASSERT_EQ("[1, 2, 3, 4]", parseAndPrint("[1, 2, 3, 4];"));
    ASSERT_EQ("[]", parseAndPrint("[];"));
    return true;
}

TEST(ParseArrayIndexing) {
    ASSERT_EQ("(index arr 2)", parseAndPrint("arr[2];"));
    ASSERT_EQ("(index (index matrix 0) 1)", parseAndPrint("matrix[0][1];"));
    return true;
}

// ---------- Syntax Error Recovery --------------------------------------------

TEST(ParserRecoveryCount) {
    // 3 separate syntax errors
    std::string source = 
        "let x = ;\n"
        "let y = 10;\n"
        "let z = 5 + ;\n"
        "print(a + );\n";
    
    ASSERT_EQ(3u, parseErrorCount(source));
    return true;
}

// ============================================================================
// Main — Test Runner
// ============================================================================

int main() {
    std::cout << kBold << kYellow
              << "╔══════════════════════════════════════╗\n"
              << "║       Nova Parser — Test Suite       ║\n"
              << "╚══════════════════════════════════════╝\n"
              << kReset << "\n";

    int passed = 0;
    int failed = 0;
    const auto& tests = getTests();

    for (const auto& test : tests) {
        // Suppress compiler diagnostics during tests to keep output neat.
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
