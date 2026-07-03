// ============================================================================
// Nova Compiler — ErrorReporter Implementation
// ============================================================================

#include <Nova/Utils/ErrorReporter.hpp>
#include <Nova/Utils/SourceFile.hpp>

#include <iostream>   // std::cerr
#include <string>

namespace Nova {

// ============================================================================
// Constructor
// ============================================================================

ErrorReporter::ErrorReporter(const SourceFile& sourceFile)
    : sourceFile_(sourceFile)
{}

// ============================================================================
// report — The core diagnostic formatting method
// ============================================================================
// This is where the magic happens. A single diagnostic looks like:
//
//   example.nova:15:8: error: unexpected character '@'
//
//       print(@abc);
//             ^
//
// Let's break down each line:
//   1. Location + severity + message  (always printed)
//   2. Blank line for visual separation
//   3. Source line with leading whitespace for indentation
//   4. Caret line with '^' or '^^^' underline at the exact column
//   5. Blank line after for separation from the next diagnostic
//
// WHY STDERR?
// All compilers print diagnostics to stderr, not stdout. This allows
// piping the compiler's normal output (token dump, AST dump) to a file
// while still seeing errors in the terminal.
// ============================================================================

void ErrorReporter::report(
    DiagnosticLevel level,
    const SourceLocation& location,
    const std::string& message,
    std::size_t length)
{
    // Track counts for the hasErrors() / exit code check.
    if (level == DiagnosticLevel::Error) {
        ++errorCount_;
    } else if (level == DiagnosticLevel::Warning) {
        ++warningCount_;
    }

    const char* color = levelToColor(level);
    std::string_view label = levelToString(level);

    // Line 1: "filename:line:column: error: message"
    // The format matches GCC/Clang exactly so that editors (VS Code, Vim)
    // can parse the output and jump to the error location.
    std::cerr << kWhite << location.toString() << ": "
              << color << label << ": "
              << kReset << message << "\n";

    // Lines 2-4: Source context with caret underline.
    // Only show source context if we have a valid line number.
    std::string_view sourceLine = sourceFile_.getLine(location.line);
    if (!sourceLine.empty()) {
        std::cerr << "\n";

        // Print the source line with indentation.
        std::cerr << "    " << sourceLine << "\n";

        // Build the caret line:
        // - (column - 1) spaces to reach the error position
        // - 'length' caret characters (^) to underline the error
        //
        // Example: if column = 8 and length = 3:
        //     print(@abc);
        //            ^^^
        std::string caretLine(location.column - 1, ' ');

        // Use at least 1 caret, even if length is 0.
        std::size_t underlineLength = (length > 0) ? length : 1;
        caretLine += std::string(underlineLength, '^');

        std::cerr << "    " << kGreen << caretLine << kReset << "\n";
    }

    std::cerr << "\n";
}

// ============================================================================
// Convenience methods — delegate to report() with the appropriate level
// ============================================================================

void ErrorReporter::reportError(
    const SourceLocation& location,
    const std::string& message,
    std::size_t length)
{
    report(DiagnosticLevel::Error, location, message, length);
}

void ErrorReporter::reportWarning(
    const SourceLocation& location,
    const std::string& message,
    std::size_t length)
{
    report(DiagnosticLevel::Warning, location, message, length);
}

void ErrorReporter::reportNote(
    const SourceLocation& location,
    const std::string& message,
    std::size_t length)
{
    report(DiagnosticLevel::Note, location, message, length);
}

// ============================================================================
// levelToString — Maps severity to its display label
// ============================================================================

std::string_view ErrorReporter::levelToString(DiagnosticLevel level) {
    switch (level) {
        case DiagnosticLevel::Error:   return "error";
        case DiagnosticLevel::Warning: return "warning";
        case DiagnosticLevel::Note:    return "note";
    }
    // Unreachable, but compilers warn without a default.
    return "unknown";
}

// ============================================================================
// levelToColor — Maps severity to ANSI color codes
// ============================================================================

const char* ErrorReporter::levelToColor(DiagnosticLevel level) {
    switch (level) {
        case DiagnosticLevel::Error:   return kRed;
        case DiagnosticLevel::Warning: return kYellow;
        case DiagnosticLevel::Note:    return kCyan;
    }
    return kReset;
}

} // namespace Nova
