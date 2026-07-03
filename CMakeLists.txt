# ============================================================================
# Nova Programming Language — Root CMake Configuration
# ============================================================================
# CMake 3.20+ is required for C++20 support and modern CMake features.
# This is the entry point for the entire build system.
# ============================================================================

cmake_minimum_required(VERSION 3.20)

# Define the project.
# VERSION follows semantic versioning: major.minor.patch
# LANGUAGES CXX tells CMake this is a C++-only project (no C compiler needed).
project(Nova
    VERSION 0.1.0
    DESCRIPTION "Nova Programming Language Compiler/Interpreter"
    LANGUAGES CXX
)

# ============================================================================
# Global Compiler Settings
# ============================================================================

# Require C++20 — we use std::format, concepts, ranges, designated initializers.
set(CMAKE_CXX_STANDARD 20)

# Don't fall back to an older standard if C++20 isn't available — fail loudly.
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Don't use compiler-specific extensions (e.g., GNU extensions).
# This ensures our code is portable across compilers.
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable strict warnings. In a real compiler project, warnings are errors.
# -Wall:     Enable most warnings
# -Wextra:   Enable extra warnings not covered by -Wall
# -Wpedantic: Enforce strict ISO C++ compliance
# -Werror:   Treat all warnings as errors (optional, enable when code is stable)
add_compile_options(-Wall -Wextra -Wpedantic)

# ============================================================================
# Subdirectories
# ============================================================================

# Source code — builds the Nova library and executable.
add_subdirectory(src)

# Tests — builds and registers test executables with CTest.
enable_testing()
add_subdirectory(tests)
