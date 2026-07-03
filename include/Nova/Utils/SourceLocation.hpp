// ============================================================================
// Nova Compiler — SourceLocation
// ============================================================================
// A lightweight value type that records a position in a source file.
//
// DESIGN DECISIONS:
// • This is a struct, not a class — it's a pure data holder with no invariants
//   to protect. Using a struct signals "this is just data" to other engineers.
// • We store string_view for the filename to avoid copying. The SourceFile
//   object owns the actual filename string and outlives all SourceLocations.
// • Line and column are 1-indexed (not 0-indexed) because that's what every
//   editor, terminal, and developer expects. GCC, Clang, and Rustc all use
//   1-indexed positions.
//
// INTERVIEW TALKING POINT:
// "SourceLocation is a value type that flows through every compiler phase.
//  It's created by the Lexer, stored in Tokens, transferred to AST nodes,
//  and consumed by the ErrorReporter. This avoids coupling any phase to
//  the file I/O layer."
//
// TIME/SPACE COMPLEXITY:
// • sizeof(SourceLocation) = ~24 bytes (pointer + size_t + two size_t)
// • Copying is O(1) — string_view is a non-owning pointer+length pair
// ============================================================================

#ifndef NOVA_UTILS_SOURCE_LOCATION_HPP
#define NOVA_UTILS_SOURCE_LOCATION_HPP

#include <cstddef>      // std::size_t
#include <string>        // std::string
#include <string_view>   // std::string_view

namespace Nova {

/// Represents a specific position (file, line, column) in the source code.
/// Used throughout the compiler for error reporting and diagnostics.
struct SourceLocation {
    std::string_view filename;   ///< Name of the source file (non-owning).
    std::size_t line   = 1;      ///< 1-indexed line number.
    std::size_t column = 1;      ///< 1-indexed column number.

    /// Format as "filename:line:column" for error messages.
    /// Example: "example.nova:15:8"
    [[nodiscard]] std::string toString() const {
        return std::string(filename) + ":" +
               std::to_string(line) + ":" +
               std::to_string(column);
    }
};

} // namespace Nova

#endif // NOVA_UTILS_SOURCE_LOCATION_HPP
