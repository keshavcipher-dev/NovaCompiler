// ============================================================================
// Nova Compiler — CLI Entry Point
// ============================================================================
// This is the main executable for the Nova compiler. In Phase 1, it:
//   1. Reads a .nova source file
//   2. Runs the Lexer to produce tokens
//   3. Prints the tokens in a formatted table
//   4. Reports any errors found during lexing
//
// Usage:
//   nova <filename.nova>
//
// Example output:
//   ┌──────────────────┬──────────────┬────────┐
//   │ Type             │ Lexeme       │ Loc    │
//   ├──────────────────┼──────────────┼────────┤
//   │ Let              │ let          │ 1:1    │
//   │ Identifier       │ x            │ 1:5    │
//   │ Equal            │ =            │ 1:7    │
//   │ IntegerLiteral   │ 42           │ 1:9    │
//   │ Semicolon        │ ;            │ 1:11   │
//   │ Eof              │              │ 2:1    │
//   └──────────────────┴──────────────┴────────┘
//
// EXIT CODES:
//   0 — Success (no errors)
//   1 — Usage error (wrong number of arguments)
//   2 — File error (can't open the source file)
//   3 — Compilation error (lexer found errors in the source)
// ============================================================================

#include <Nova/Lexer/Lexer.hpp>
#include <Nova/Lexer/Token.hpp>
#include <Nova/Parser/Parser.hpp>
#include <Nova/AST/ASTPrinter.hpp>
#include <Nova/Semantic/SemanticAnalyzer.hpp>
#include <Nova/Interpreter/Interpreter.hpp>
#include <Nova/VM/BytecodeCompiler.hpp>
#include <Nova/VM/VM.hpp>
#include <Nova/Codegen/Codegen.hpp>
#include <Nova/Utils/SourceFile.hpp>
#include <Nova/Utils/ErrorReporter.hpp>

#include <iostream>     // std::cout, std::cerr
#include <iomanip>      // std::setw, std::left
#include <string>
#include <fstream>
#include <cstdlib>      // EXIT_SUCCESS, EXIT_FAILURE

namespace {

// ANSI color codes for compiler messages.
constexpr const char* kReset  = "\033[0m";
constexpr const char* kBold   = "\033[1m";
constexpr const char* kCyan   = "\033[1;36m";
constexpr const char* kGreen  = "\033[1;32m";
constexpr const char* kDim    = "\033[2m";
constexpr const char* kRed    = "\033[1;31m";

/// Print usage instructions.
void printUsage(const char* programName) {
    std::cerr << "Usage: " << programName << " <source-file.nova>\n";
    std::cerr << "\nExample:\n";
    std::cerr << "  " << programName << " examples/hello.nova\n";
}

/// Print the Nova compiler banner.
void printBanner() {
    std::cout << kCyan << kBold
              << "╔══════════════════════════════════════╗\n"
              << "║       Nova Compiler v0.1.0           ║\n"
              << "║          Phase 5: Interpreter        ║\n"
              << "╚══════════════════════════════════════╝\n"
              << kReset << "\n";
}

} // anonymous namespace

int main(int argc, char* argv[]) {
    // --- Argument Validation ---
    if (argc != 2) {
        printUsage(argv[0]);
        return 1;
    }

    std::string filepath = argv[1];

    // --- Print Banner ---
    printBanner();

    // --- Load Source File ---
    std::cout << "Loading: " << filepath << "\n\n";
    auto sourceFile = Nova::SourceFile::loadFromFile(filepath);
    if (!sourceFile.has_value()) {
        std::cerr << kDim << "error: " << kReset
                  << "could not open file '" << filepath << "'\n";
        return 2;
    }

    // --- Run Lexer ---
    Nova::ErrorReporter reporter(sourceFile.value());
    Nova::Lexer lexer(sourceFile.value(), reporter);
    auto tokens = lexer.tokenize();

    if (reporter.hasErrors()) {
        std::cerr << "\n" << kBold << "\033[1;31m"
                  << "Lexing failed with " << reporter.getErrorCount()
                  << " error(s)." << kReset << "\n";
        return 3;
    }

    // --- Run Parser ---
    std::cout << "Parsing AST...\n";
    Nova::Parser parser(std::move(tokens), reporter);
    auto ast = parser.parse();

    if (reporter.hasErrors()) {
        std::cerr << "\n" << kBold << "\033[1;31m"
                  << "Parsing failed with " << reporter.getErrorCount()
                  << " error(s)." << kReset << "\n";
        return 3;
    }

    // --- Run Semantic Analyzer ---
    std::cout << "Analyzing semantics...\n";
    Nova::SemanticAnalyzer analyzer(reporter);
    analyzer.analyze(ast);

    if (reporter.hasErrors()) {
        std::cerr << "\n" << kBold << "\033[1;31m"
                  << "Semantic check failed with " << reporter.getErrorCount()
                  << " error(s)." << kReset << "\n";
        return 3;
    }

    // --- Compile AST to C Source ---
    std::cout << "Compiling AST to C source...\n";
    Nova::Codegen codegen;
    std::string cCode;
    try {
        cCode = codegen.generate(ast);
    } catch (const std::exception& e) {
        std::cerr << "\n" << kBold << "\033[1;31m"
                  << "Codegen failed: " << e.what() << kReset << "\n";
        return 3;
    }

    // --- Write C Code to Temporary File ---
    std::ofstream cFile("temp_out.c");
    if (!cFile.is_open()) {
        std::cerr << kRed << kBold << "Failed to write temporary C code file." << kReset << "\n";
        return 3;
    }
    cFile << cCode;
    cFile.close();

    // --- Invoke GCC to Compile Native Binary ---
    std::cout << "Invoking GCC to build native executable...\n";
    int compileRes = std::system("gcc temp_out.c -O2 -o out.exe");
    std::remove("temp_out.c"); // clean up C source file

    if (compileRes != 0) {
        std::cerr << kRed << kBold << "GCC compilation failed." << kReset << "\n";
        std::remove("out.exe");
        return 4;
    }

    // --- Run Native Executable ---
    std::cout << "Executing native binary...\n" << std::flush;
    std::cout << kCyan << "--------------------------------------------------\n" << kReset << std::flush;
    
    int runRes = std::system(".\\out.exe");
    
    std::cout << kCyan << "--------------------------------------------------\n" << kReset << std::flush;
    
    std::remove("out.exe"); // clean up executable binary

    if (runRes != 0) {
        std::cerr << kRed << kBold << "Native binary execution failed with status: " << runRes << kReset << "\n";
        return 5;
    }

    std::cout << kGreen << "Execution completed successfully." << kReset << "\n";
    return EXIT_SUCCESS;
}
