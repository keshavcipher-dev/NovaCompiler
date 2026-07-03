// ============================================================================
// Nova Compiler — ErrorReporter
// ============================================================================
// Centralized diagnostic system for all compiler phases.
//
// DESIGN DECISIONS:
// • All compiler phases (Lexer, Parser, Semantic, etc.) report errors through
//   this single class. This ensures consistent formatting across the entire
//   compiler pipeline. In Clang, this role is played by DiagnosticsEngine.
// • We support three severity levels: Error, Warning, Note — matching the
//   standard GCC/Clang convention.
// • Error output includes the source line and a caret (^) underline pointing
//   at the exact column. This is what makes error messages professional.
// • ANSI color codes are used for terminal output (red = error, yellow = warning,
//   cyan = note). This works in VS Code terminal, Windows Terminal, and most
//   modern terminals.
//
// INTERVIEW TALKING POINT:
// "The ErrorReporter follows the Single Responsibility Principle — it only
//  handles formatting and displaying diagnostics. Compiler phases don't need
//  to know how errors are rendered; they just call reportError() with a
//  location, message, and optional underline length."
//
// DESIGN PATTERN:
// This is a Service class — injected into compiler phases via constructor.
// It's not a Singleton because that would make testing harder. In tests,
// you can create a separate ErrorReporter and inspect its error count.
// ============================================================================

#ifndef NOVA_UTILS_ERROR_REPORTER_HPP
#define NOVA_UTILS_ERROR_REPORTER_HPP

#include <Nova/Utils/SourceLocation.hpp>

#include <cstddef>       // std::size_t
#include <string>         // std::string
#include <string_view>    // std::string_view

namespace Nova {

// Forward declaration — avoids circular header dependency.
class SourceFile;

/// Severity levels for diagnostic messages.
enum class DiagnosticLevel {
    Error,     ///< Compilation error — prevents execution.
    Warning,   ///< Potential issue — compilation continues.
    Note       ///< Additional context for a previous error/warning.
};

/// Centralized error reporting for all compiler phases.
/// Formats diagnostics with source context, caret underlines, and ANSI colors.
class ErrorReporter {
public:
    // -- Construction ---------------------------------------------------------

    /// Create an ErrorReporter bound to a specific source file.
    /// The SourceFile reference is used to retrieve source lines for display.
    /// @param sourceFile  The source file being compiled (must outlive this object).
    explicit ErrorReporter(const SourceFile& sourceFile);

    // -- Reporting Diagnostics ------------------------------------------------

    /// Report a diagnostic with full source context.
    /// @param level     Severity (Error, Warning, Note).
    /// @param location  Where in the source code the issue was found.
    /// @param message   Human-readable description of the issue.
    /// @param length    Number of characters to underline (default = 1).
    void report(DiagnosticLevel level,
                const SourceLocation& location,
                const std::string& message,
                std::size_t length = 1);

    /// Convenience: report an error.
    void reportError(const SourceLocation& location,
                     const std::string& message,
                     std::size_t length = 1);

    /// Convenience: report a warning.
    void reportWarning(const SourceLocation& location,
                       const std::string& message,
                       std::size_t length = 1);

    /// Convenience: report a note.
    void reportNote(const SourceLocation& location,
                    const std::string& message,
                    std::size_t length = 1);

    // -- Status ---------------------------------------------------------------

    /// Returns true if any errors have been reported.
    [[nodiscard]] bool hasErrors() const noexcept { return errorCount_ > 0; }

    /// Number of errors reported so far.
    [[nodiscard]] std::size_t getErrorCount() const noexcept { return errorCount_; }

    /// Number of warnings reported so far.
    [[nodiscard]] std::size_t getWarningCount() const noexcept { return warningCount_; }

private:
    // -- ANSI Color Codes -----------------------------------------------------
    // These are escape sequences that terminals interpret as color instructions.
    // \033[ is the "escape" prefix, followed by a color code, and 'm' to apply.
    // \033[0m resets to default terminal color.

    static constexpr const char* kReset   = "\033[0m";
    static constexpr const char* kRed     = "\033[1;31m";   // Bold red
    static constexpr const char* kYellow  = "\033[1;33m";   // Bold yellow
    static constexpr const char* kCyan    = "\033[1;36m";   // Bold cyan
    static constexpr const char* kWhite   = "\033[1;37m";   // Bold white
    static constexpr const char* kGreen   = "\033[1;32m";   // Bold green

    /// Get the display string for a severity level (e.g., "error", "warning").
    [[nodiscard]] static std::string_view levelToString(DiagnosticLevel level);

    /// Get the ANSI color code for a severity level.
    [[nodiscard]] static const char* levelToColor(DiagnosticLevel level);

    const SourceFile& sourceFile_;   ///< Reference to the source file (for line lookup).
    std::size_t errorCount_   = 0;   ///< Running count of errors.
    std::size_t warningCount_ = 0;   ///< Running count of warnings.
};

} // namespace Nova

#endif // NOVA_UTILS_ERROR_REPORTER_HPP
