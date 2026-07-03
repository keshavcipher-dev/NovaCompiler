// ============================================================================
// Nova Compiler — SourceFile Implementation
// ============================================================================

#include <Nova/Utils/SourceFile.hpp>

#include <fstream>    // std::ifstream
#include <iterator>   // std::istreambuf_iterator
#include <utility>    // std::move

namespace Nova {

// ============================================================================
// Private Constructor
// ============================================================================
// Takes ownership of the filename and source strings, then builds the
// line index. This constructor is private — users go through the factory
// methods which handle error cases.
// ============================================================================

SourceFile::SourceFile(std::string name, std::string source)
    : filename_(std::move(name))
    , source_(std::move(source))
{
    buildLineIndex();
}

// ============================================================================
// Factory: Load from disk
// ============================================================================
// Uses std::ifstream with istreambuf_iterator to read the entire file into
// a string in one shot. This is idiomatic modern C++ — no manual buffer
// management, no fread/fclose cleanup.
//
// Returns std::optional<SourceFile>:
//   - std::nullopt  if the file can't be opened (doesn't exist, permission denied)
//   - SourceFile    on success
//
// WHY NOT EXCEPTIONS?
// In a compiler, a missing file is a normal, expected error condition, not
// an exceptional one. Using std::optional communicates this at the type level.
// ============================================================================

std::optional<SourceFile> SourceFile::loadFromFile(const std::string& filepath) {
    // Open the file in binary mode to preserve line endings exactly as-is.
    // This matters for accurate column tracking.
    std::ifstream file(filepath, std::ios::binary);

    if (!file.is_open()) {
        return std::nullopt;
    }

    // Read the entire file into a string.
    // istreambuf_iterator reads raw bytes without skipping whitespace.
    // The default-constructed iterator acts as the "end" sentinel.
    std::string source(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    // Use the private constructor (we're inside the class, so we can access it).
    return SourceFile(filepath, std::move(source));
}

// ============================================================================
// Factory: Create from string (for testing)
// ============================================================================
// Allows creating a SourceFile without touching the filesystem.
// Essential for unit tests — you don't want tests to depend on external files.
// ============================================================================

SourceFile SourceFile::fromString(const std::string& name, std::string source) {
    return SourceFile(name, std::move(source));
}

// ============================================================================
// getLine — O(1) line retrieval
// ============================================================================
// Given a 1-indexed line number, returns a string_view of that line.
// Uses the pre-built lineOffsets_ vector for direct lookup.
//
// Example: If source = "let x = 5;\nlet y = 10;\n"
//   lineOffsets_ = {0, 11, 23}
//   getLine(1) → source[0..10]  → "let x = 5;"
//   getLine(2) → source[11..22] → "let y = 10;"
// ============================================================================

std::string_view SourceFile::getLine(std::size_t lineNumber) const {
    // Bounds check — line numbers are 1-indexed.
    if (lineNumber == 0 || lineNumber > lineOffsets_.size()) {
        return {};
    }

    // Convert to 0-indexed.
    std::size_t index = lineNumber - 1;
    std::size_t start = lineOffsets_[index];

    // The end of this line is either:
    //   - The start of the next line (if there is one), or
    //   - The end of the source text.
    std::size_t end;
    if (index + 1 < lineOffsets_.size()) {
        end = lineOffsets_[index + 1];
    } else {
        end = source_.size();
    }

    // Strip trailing \r\n or \n for clean display.
    while (end > start && (source_[end - 1] == '\n' || source_[end - 1] == '\r')) {
        --end;
    }

    return std::string_view(source_).substr(start, end - start);
}

// ============================================================================
// buildLineIndex — O(n) one-time cost
// ============================================================================
// Scans the source text and records the byte offset where each line begins.
// Line 1 always starts at offset 0.
// Every '\n' character marks the start of the next line at (position + 1).
//
// This is the classic "precompute for fast lookup" pattern:
//   Build time:  O(n)
//   Lookup time: O(1)
//   Extra space: O(L) where L = number of lines
// ============================================================================

void SourceFile::buildLineIndex() {
    // Line 1 always starts at offset 0.
    lineOffsets_.push_back(0);

    for (std::size_t i = 0; i < source_.size(); ++i) {
        if (source_[i] == '\n') {
            // The next line starts at the character after '\n'.
            lineOffsets_.push_back(i + 1);
        }
    }
}

} // namespace Nova
