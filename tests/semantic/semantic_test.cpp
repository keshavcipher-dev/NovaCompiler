// ============================================================================
// Nova Compiler — Semantic Analysis Unit Tests
// ============================================================================
// Verifies symbol table resolution, duplicate definition detection, variable
// shadowing, implicit type promotion, array checks, and function call safety.
// ============================================================================

#include <Nova/Lexer/Lexer.hpp>
#include <Nova/Parser/Parser.hpp>
#include <Nova/Semantic/SemanticAnalyzer.hpp>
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

// Helper: parse and analyze a string, returning the number of semantic errors.
std::size_t getSemanticErrors(const std::string& source) {
    auto file = Nova::SourceFile::fromString("<test>", source);
    Nova::ErrorReporter reporter(file);
    
    Nova::Lexer lexer(file, reporter);
    auto tokens = lexer.tokenize();
    if (reporter.hasErrors()) return reporter.getErrorCount(); // Lexer errors
    
    Nova::Parser parser(std::move(tokens), reporter);
    auto ast = parser.parse();
    if (reporter.hasErrors()) return reporter.getErrorCount(); // Parser errors
    
    Nova::SemanticAnalyzer analyzer(reporter);
    analyzer.analyze(ast);
    
    return reporter.getErrorCount();
}

} // anonymous namespace

// ============================================================================
// Test Cases
// ============================================================================

// ---------- Variable Scoping & Redefinition ---------------------------------

TEST(ValidVariableShadowing) {
    // Inner blocks can shadow variables in outer scopes
    std::string source = 
        "let x = 5;\n"
        "{\n"
        "    let x = 10;\n"
        "}\n";
    ASSERT_EQ(0u, getSemanticErrors(source));
    return true;
}

TEST(InvalidVariableRedefinition) {
    // Cannot redefine variable in the exact same block scope
    std::string source = 
        "let x = 5;\n"
        "let x = 10;\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

TEST(UndefinedVariableAccess) {
    // Cannot reference undefined names
    std::string source = "let y = x + 5;\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

// ---------- Assignment & Type Matching ---------------------------------------

TEST(ValidAssignments) {
    std::string source = 
        "let x = 5;\n"
        "x = 20;\n"
        "let f = 3.14;\n"
        "f = 10.5;\n";
    ASSERT_EQ(0u, getSemanticErrors(source));
    return true;
}

TEST(AssignmentTypeMismatch) {
    // Cannot assign string to integer variable
    std::string source = 
        "let x = 5;\n"
        "x = \"hello\";\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

// ---------- Implicit Type Promotions ----------------------------------------

TEST(ImplicitPromotionIntToFloat) {
    // Assigning integer literal to Float type (or adding int to float) is allowed.
    // e.g. let floatVal = 3.14; floatVal = 10;
    std::string source = 
        "let val = 3.14;\n"
        "val = 10;\n" // 10 is Int, val is Float, compatible
        "let result = val + 5;\n"; // result is Float
    ASSERT_EQ(0u, getSemanticErrors(source));
    return true;
}

// ---------- Operator Restrictions --------------------------------------------

TEST(InvalidArithmeticOnBool) {
    // Cannot perform addition on boolean type
    std::string source = 
        "let flag = true;\n"
        "let result = flag + 5;\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

TEST(InvalidModuloOnFloat) {
    // Modulo requires integer operands
    std::string source = "let result = 5.5 % 2;\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

TEST(ValidStringConcatenation) {
    std::string source = 
        "let s = \"hello\" + \" world\";\n"
        "let s2 = s + 'A';\n";
    ASSERT_EQ(0u, getSemanticErrors(source));
    return true;
}

// ---------- Array Scopes & Indexing ------------------------------------------

TEST(ArrayElementsTypesMismatch) {
    // Arrays must contain elements of compatible types
    std::string source = "let arr = [1, \"hello\", 3];\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

TEST(ValidArrayIndexing) {
    std::string source = 
        "let arr = [1, 2, 3];\n"
        "let val = arr[0];\n";
    ASSERT_EQ(0u, getSemanticErrors(source));
    return true;
}

TEST(InvalidArrayIndexType) {
    // Index must evaluate to Int
    std::string source = 
        "let arr = [1, 2, 3];\n"
        "let val = arr[\"index\"];\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

TEST(IndexOnNonArrayType) {
    std::string source = 
        "let x = 5;\n"
        "let val = x[0];\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

// ---------- Function Signatures & Call Contracts -----------------------------

TEST(ValidRecursiveFunction) {
    std::string source = 
        "func fib(n) {\n"
        "    if (n <= 1) { return n; }\n"
        "    return fib(n - 1) + fib(n - 2);\n"
        "}\n"
        "let result = fib(10);\n";
    ASSERT_EQ(0u, getSemanticErrors(source));
    return true;
}

TEST(FunctionCallWrongArgCount) {
    // Expected 2 parameters, provided 1
    std::string source = 
        "func add(a, b) {\n"
        "    return a + b;\n"
        "}\n"
        "add(5);\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

TEST(FunctionCallArgTypeMismatch) {
    // Expects Int parameters, got String argument
    std::string source = 
        "func add(a, b) {\n"
        "    return a + b;\n"
        "}\n"
        "add(5, \"hello\");\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

TEST(GlobalReturnStatementViolation) {
    // Return statements are forbidden in global scope
    std::string source = "return 10;\n";
    ASSERT_EQ(1u, getSemanticErrors(source));
    return true;
}

// ============================================================================
// Main — Test Runner
// ============================================================================

int main() {
    std::cout << kBold << kYellow
              << "╔══════════════════════════════════════╗\n"
              << "║      Nova Semantic — Test Suite      ║\n"
              << "╚══════════════════════════════════════╝\n"
              << kReset << "\n";

    int passed = 0;
    int failed = 0;
    const auto& tests = getTests();

    for (const auto& test : tests) {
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
