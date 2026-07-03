// ============================================================================
// Nova Compiler — Execution Unit Tests (AST, VM, and C Codegen)
// ============================================================================
// Verifies runtime execution correctness across AST and VM backends, and
// checks generated C source structures for compile-ready C99 code.
// ============================================================================

#include <Nova/Lexer/Lexer.hpp>
#include <Nova/Parser/Parser.hpp>
#include <Nova/Semantic/SemanticAnalyzer.hpp>
#include <Nova/Interpreter/Interpreter.hpp>
#include <Nova/VM/BytecodeCompiler.hpp>
#include <Nova/VM/VM.hpp>
#include <Nova/Codegen/Codegen.hpp>
#include <Nova/Utils/SourceFile.hpp>
#include <Nova/Utils/ErrorReporter.hpp>

#include <iostream>
#include <sstream>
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

#define ASSERT_CONTAINS(haystack, needle)                                \
    do {                                                                 \
        std::string _haystack = (haystack);                              \
        std::string _needle = (needle);                                  \
        if (_haystack.find(_needle) == std::string::npos) {              \
            std::cerr << kRed << "  FAIL: " << kReset                    \
                      << __FILE__ << ":" << __LINE__ << "\n"             \
                      << "    Expected to find: " << kGreen << _needle   \
                      << kReset << "\n"                                  \
                      << "    Inside C code:\n" << kBold << _haystack    \
                      << kReset << "\n";                                 \
            return false;                                                \
        }                                                                \
    } while (0)

// Helper: runs the source code through AST Tree-Walking Interpreter and captures stdout.
std::string runAndCaptureAST(const std::string& source) {
    auto file = Nova::SourceFile::fromString("<test>", source);
    Nova::ErrorReporter reporter(file);
    
    Nova::Lexer lexer(file, reporter);
    auto tokens = lexer.tokenize();
    if (reporter.hasErrors()) return "LEX_ERROR";
    
    Nova::Parser parser(std::move(tokens), reporter);
    auto ast = parser.parse();
    if (reporter.hasErrors()) return "PARSE_ERROR";
    
    Nova::SemanticAnalyzer analyzer(reporter);
    analyzer.analyze(ast);
    if (reporter.hasErrors()) return "SEMANTIC_ERROR";
    
    std::stringstream buffer;
    std::streambuf* oldCout = std::cout.rdbuf(buffer.rdbuf());
    
    Nova::Interpreter interpreter;
    interpreter.interpret(ast);
    
    std::cout.rdbuf(oldCout);
    return buffer.str();
}

// Helper: runs the source code through Bytecode Compiler & Stack VM and captures stdout.
std::string runAndCaptureVM(const std::string& source) {
    auto file = Nova::SourceFile::fromString("<test>", source);
    Nova::ErrorReporter reporter(file);
    
    Nova::Lexer lexer(file, reporter);
    auto tokens = lexer.tokenize();
    if (reporter.hasErrors()) return "LEX_ERROR";
    
    Nova::Parser parser(std::move(tokens), reporter);
    auto ast = parser.parse();
    if (reporter.hasErrors()) return "PARSE_ERROR";
    
    Nova::SemanticAnalyzer analyzer(reporter);
    analyzer.analyze(ast);
    if (reporter.hasErrors()) return "SEMANTIC_ERROR";
    
    Nova::BytecodeCompiler compiler;
    Nova::Chunk chunk = compiler.compile(ast);
    
    std::stringstream buffer;
    std::streambuf* oldCout = std::cout.rdbuf(buffer.rdbuf());
    
    Nova::VM vm;
    Nova::InterpretResult result = vm.interpret(chunk);
    
    std::cout.rdbuf(oldCout);
    
    if (result == Nova::InterpretResult::INTERPRET_RUNTIME_ERROR) {
        return "VM_RUNTIME_ERROR";
    }
    return buffer.str();
}

// Helper: compiles the source code into C code string.
std::string runAndGenerateC(const std::string& source) {
    auto file = Nova::SourceFile::fromString("<test>", source);
    Nova::ErrorReporter reporter(file);
    
    Nova::Lexer lexer(file, reporter);
    auto tokens = lexer.tokenize();
    if (reporter.hasErrors()) return "LEX_ERROR";
    
    Nova::Parser parser(std::move(tokens), reporter);
    auto ast = parser.parse();
    if (reporter.hasErrors()) return "PARSE_ERROR";
    
    Nova::SemanticAnalyzer analyzer(reporter);
    analyzer.analyze(ast);
    if (reporter.hasErrors()) return "SEMANTIC_ERROR";
    
    Nova::Codegen codegen;
    return codegen.generate(ast);
}

} // anonymous namespace

// ============================================================================
// Test Cases
// ============================================================================

TEST(ArithmeticEvaluation) {
    std::string source = 
        "let x = 10 + 20 * 2;\n"
        "print(x);\n"
        "let y = (10 + 20) * 2;\n"
        "print(y);\n"
        "let z = 5 % 2;\n"
        "print(z);\n";
    std::string expected = "50\n60\n1\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "int64_t nova_x;");
    ASSERT_CONTAINS(cCode, "nova_x = (10 + (20 * 2));");
    ASSERT_CONTAINS(cCode, "printf(\"%lld\\n\", nova_x);");
    return true;
}

TEST(FloatPromotionsAndDivision) {
    std::string source = 
        "let x = 10 + 3.14;\n"
        "print(x);\n"
        "let divVal = 5.0 / 2.0;\n"
        "print(divVal);\n";
    std::string expected = "13.140000\n2.500000\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "double nova_x;");
    ASSERT_CONTAINS(cCode, "double nova_divVal;");
    ASSERT_CONTAINS(cCode, "nova_divVal = (5.0 / 2.0);");
    ASSERT_CONTAINS(cCode, "printf(\"%f\\n\", nova_divVal);");
    return true;
}

TEST(LogicalExpressions) {
    std::string source = 
        "let cond1 = true && false;\n"
        "print(cond1);\n"
        "let cond2 = true || false;\n"
        "print(cond2);\n"
        "let cond3 = !true;\n"
        "print(cond3);\n";
    std::string expected = "false\ntrue\nfalse\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "bool nova_cond1;");
    ASSERT_CONTAINS(cCode, "bool nova_cond2;");
    ASSERT_CONTAINS(cCode, "print_bool(nova_cond1);");
    return true;
}

TEST(StringConcatenation) {
    std::string source = 
        "let s = \"hello\" + \" world\";\n"
        "print(s);\n"
        "let s2 = s + 'A';\n"
        "print(s2);\n";
    std::string expected = "hello world\nhello worldA\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "const char* nova_s;");
    ASSERT_CONTAINS(cCode, "nova_s = concat_strings(\"hello\", \" world\");");
    ASSERT_CONTAINS(cCode, "nova_s2 = concat_string_char(nova_s, 'A');");
    return true;
}

TEST(ConditionalExecution) {
    std::string source = 
        "let x = 10;\n"
        "if (x > 5) {\n"
        "    print(\"greater\");\n"
        "} else {\n"
        "    print(\"lesser\");\n"
        "}\n";
    std::string expected = "greater\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "if ((nova_x > 5)) {");
    ASSERT_CONTAINS(cCode, "printf(\"%s\\n\", \"greater\");");
    ASSERT_CONTAINS(cCode, "} else {");
    return true;
}

TEST(WhileLoopExecution) {
    std::string source = 
        "let i = 0;\n"
        "while (i < 3) {\n"
        "    print(i);\n"
        "    i = i + 1;\n"
        "}\n";
    std::string expected = "0\n1\n2\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "while ((nova_i < 3)) {");
    ASSERT_CONTAINS(cCode, "nova_i = (nova_i + 1);");
    return true;
}

TEST(ForLoopExecution) {
    std::string source = 
        "for (let i = 0; i < 3; i = i + 1) {\n"
        "    print(i);\n"
        "}\n";
    std::string expected = "0\n1\n2\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "int64_t nova_i;");
    ASSERT_CONTAINS(cCode, "nova_i = 0;");
    ASSERT_CONTAINS(cCode, "while ((nova_i < 3)) {");
    ASSERT_CONTAINS(cCode, "nova_i = (nova_i + 1);");
    return true;
}

TEST(RecursiveFibonacciFunction) {
    std::string source = 
        "func fib(n) {\n"
        "    if (n <= 1) { return n; }\n"
        "    return fib(n - 1) + fib(n - 2);\n"
        "}\n"
        "print(fib(6));\n";
    std::string expected = "8\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "int64_t nova_fib(int64_t nova_n);");
    ASSERT_CONTAINS(cCode, "int64_t nova_fib(int64_t nova_n) {");
    ASSERT_CONTAINS(cCode, "if ((nova_n <= 1)) {");
    ASSERT_CONTAINS(cCode, "return nova_n;");
    ASSERT_CONTAINS(cCode, "return (nova_fib((nova_n - 1)) + nova_fib((nova_n - 2)));");
    return true;
}

TEST(LexicalClosuresShadowing) {
    std::string source = 
        "let count = 0;\n"
        "func countUp() {\n"
        "    count = count + 1;\n"
        "    return count;\n"
        "}\n"
        "print(countUp());\n"
        "print(countUp());\n";
    std::string expected = "1\n2\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "int64_t nova_countUp() {");
    ASSERT_CONTAINS(cCode, "nova_count = (nova_count + 1);");
    return true;
}

TEST(ArrayConstructionAndSubscript) {
    std::string source = 
        "let arr = [10, 20, 30];\n"
        "print(arr[0]);\n";
    std::string expected = "10\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "int64_t* nova_arr;");
    ASSERT_CONTAINS(cCode, "nova_arr = (int64_t[]){10, 20, 30};");
    ASSERT_CONTAINS(cCode, "printf(\"%lld\\n\", ((int64_t*)(nova_arr))[0]);");
    return true;
}

TEST(NestedArrayIndexing) {
    std::string source = 
        "let matrix = [[1, 2], [3, 4]];\n"
        "print(matrix[0][1]);\n";
    std::string expected = "2\n";
    ASSERT_EQ(expected, runAndCaptureAST(source));
    ASSERT_EQ(expected, runAndCaptureVM(source));
    
    std::string cCode = runAndGenerateC(source);
    ASSERT_CONTAINS(cCode, "void** nova_matrix;");
    ASSERT_CONTAINS(cCode, "printf(\"%lld\\n\", ((int64_t*)(((void**)(nova_matrix))[0]))[1]);");
    return true;
}

// ============================================================================
// Main — Test Runner
// ============================================================================

int main() {
    std::cout << kBold << kYellow
              << "╔══════════════════════════════════════╗\n"
              << "║     Nova Execution — CTest Suite     ║\n"
              << "║       (AST, VM, and C Codegen)      ║\n"
              << "╚══════════════════════════════════════╝\n"
              << kReset << "\n";

    int passed = 0;
    int failed = 0;
    const auto& tests = getTests();

    for (const auto& test : tests) {
        bool result = test.func();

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
