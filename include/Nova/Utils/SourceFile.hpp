// ============================================================================
// Nova Compiler — SourceFile
// ============================================================================
// Loads a .nova source file into memory and provides line-level access.
//
// DESIGN DECISIONS:
// • We read the entire file into a single std::string. This is the standard
//   approach in modern compilers (Clang does this too). Source files are
//   small enough to fit in memory, and having contiguous memory allows
//   string_view references into the source without copies.
// • We build a line-offset index on load: a vector where index i holds the
//   character offset where line (i+1) starts. This allows O(1) random
//   access to any line — critical for the ErrorReporter which needs to
//   print the source line containing an error.
// • The class is move-only (deleted copy constructor) because copying a
//   SourceFile would invalidate all string_views pointing into it.
//
// INTERVIEW TALKING POINT:
// "SourceFile owns the source text and provides O(1) line lookup. We build
//  the line index during construction as a one-time O(n) cost, then every
//  subsequent line lookup is O(1). This is a classic space-time tradeoff."
//
// TIME COMPLEXITY:
// • Construction: O(n) — read file + build line index
// • getLine():    O(1) — direct index lookup
// • SPACE: O(n) for source text + O(L) for line offsets where L = number of lines
// ============================================================================

#ifndef NOVA_UTILS_SOURCE_FILE_HPP
#define NOVA_UTILS_SOURCE_FILE_HPP

#include <cstddef>        // std::size_t
#include <string>          // std::string
#include <string_view>     // std::string_view
#include <vector>          // std::vector
#include <optional>        // std::optional

namespace Nova {

/// Loads and owns the full text of a source file.
/// Provides efficient line-by-line access for error reporting.
class SourceFile {
public:
    // -- Construction ---------------------------------------------------------

    /// Load a source file from disk.
    /// @param filepath  Path to the .nova source file.
    /// @return          A SourceFile on success, std::nullopt on failure.
    ///
    /// We use a static factory method instead of a throwing constructor because:
    /// 1. File I/O can fail for many reasons (not found, permission denied).
    /// 2. Returning std::optional makes the error case explicit in the type system.
    /// 3. This follows the "no exceptions in constructors" guideline used by
    ///    Google's C++ style guide and LLVM.
    [[nodiscard]] static std::optional<SourceFile> loadFromFile(
        const std::string& filepath);

    /// Create a SourceFile from a string (useful for testing without disk I/O).
    /// @param name    A descriptive name (e.g., "<test>").
    /// @param source  The source code text.
    [[nodiscard]] static SourceFile fromString(
        const std::string& name, std::string source);

    // -- Accessors ------------------------------------------------------------

    /// Get the filename (for error messages).
    [[nodiscard]] std::string_view getFilename() const noexcept {
        return filename_;
    }

    /// Get the entire source text.
    [[nodiscard]] std::string_view getSource() const noexcept {
        return source_;
    }

    /// Get a specific line (1-indexed).
    /// Returns empty string_view if the line number is out of range.
    [[nodiscard]] std::string_view getLine(std::size_t lineNumber) const;

    /// Get the total number of lines.
    [[nodiscard]] std::size_t getLineCount() const noexcept {
        return lineOffsets_.size();
    }

    // -- Move-only (no copies) ------------------------------------------------

    SourceFile(const SourceFile&) = delete;
    SourceFile& operator=(const SourceFile&) = delete;
    SourceFile(SourceFile&&) noexcept = default;
    SourceFile& operator=(SourceFile&&) noexcept = default;

private:
    /// Private constructor — use the factory methods above.
    SourceFile(std::string name, std::string source);

    /// Build the line offset index from the source text.
    /// Called once during construction.
    void buildLineIndex();

    std::string filename_;                  ///< Name of the file.
    std::string source_;                    ///< Full source text (owned).
    std::vector<std::size_t> lineOffsets_;  ///< Byte offset of each line start.
};

} // namespace Nova

#endif // NOVA_UTILS_SOURCE_FILE_HPP
