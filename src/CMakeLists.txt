# ============================================================================
# Nova — Source Build Configuration
# ============================================================================
# This file defines two targets:
#   1. nova_lib  — A static library containing all compiler components.
#   2. nova      — The executable that links against nova_lib.
#
# Why separate them? The test executable also links against nova_lib.
# This avoids compiling the same source files twice (once for the app,
# once for tests). This is a standard pattern in professional C++ projects.
# ============================================================================

# ----------------------------------------------------------------------------
# 1. Collect source files
# ----------------------------------------------------------------------------
# We use explicit file lists instead of GLOB. CMake documentation explicitly
# warns against GLOB because it doesn't re-run when new files are added.
# In a real project, you list every source file — it's tedious but correct.
# ----------------------------------------------------------------------------

set(NOVA_SOURCES
    # Utils
    ${CMAKE_CURRENT_SOURCE_DIR}/Utils/SourceFile.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Utils/ErrorReporter.cpp

    # Lexer
    ${CMAKE_CURRENT_SOURCE_DIR}/Lexer/Lexer.cpp

    # Parser
    ${CMAKE_CURRENT_SOURCE_DIR}/Parser/Parser.cpp

    # Semantic
    ${CMAKE_CURRENT_SOURCE_DIR}/Semantic/SemanticAnalyzer.cpp

    # Interpreter
    ${CMAKE_CURRENT_SOURCE_DIR}/Interpreter/Interpreter.cpp

    # VM
    ${CMAKE_CURRENT_SOURCE_DIR}/VM/BytecodeCompiler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/VM/VM.cpp

    # Codegen
    ${CMAKE_CURRENT_SOURCE_DIR}/Codegen/Codegen.cpp
)

# ----------------------------------------------------------------------------
# 2. Build the Nova static library
# ----------------------------------------------------------------------------
# STATIC means this produces a .a file (archive of .o files).
# All compiler phases live here so both the main executable and tests
# can link against it.
# ----------------------------------------------------------------------------

add_library(nova_lib STATIC ${NOVA_SOURCES})

# Make the include/ directory available to anything that uses this library.
# PUBLIC means both this library and anything linking against it can use
# #include <Nova/Lexer/Token.hpp> etc.
target_include_directories(nova_lib PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

# ----------------------------------------------------------------------------
# 3. Build the Nova executable
# ----------------------------------------------------------------------------

add_executable(novac main.cpp)

# Link the executable against our library.
# This also transitively inherits the include directories from nova_lib.
target_link_libraries(novac PRIVATE nova_lib)
