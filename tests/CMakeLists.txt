# ============================================================================
# Nova — Test Build Configuration
# ============================================================================
# Uses CTest (built into CMake) for test discovery and execution.
# Each test is a standalone executable that returns 0 on success, non-zero
# on failure. No external test framework needed.
# ============================================================================

# ----------------------------------------------------------------------------
# Lexer Tests
# ----------------------------------------------------------------------------

add_executable(lexer_test
    ${CMAKE_CURRENT_SOURCE_DIR}/lexer/lexer_test.cpp
)

# Link against the Nova library so tests can use Lexer, Token, etc.
target_link_libraries(lexer_test PRIVATE nova_lib)

# Register with CTest so `ctest` discovers and runs this test.
# The NAME is what appears in test output.
add_test(NAME LexerTest COMMAND lexer_test)

# ----------------------------------------------------------------------------
# Parser Tests
# ----------------------------------------------------------------------------

add_executable(parser_test
    ${CMAKE_CURRENT_SOURCE_DIR}/parser/parser_test.cpp
)

target_link_libraries(parser_test PRIVATE nova_lib)

add_test(NAME ParserTest COMMAND parser_test)

# ----------------------------------------------------------------------------
# Semantic Tests
# ----------------------------------------------------------------------------

add_executable(semantic_test
    ${CMAKE_CURRENT_SOURCE_DIR}/semantic/semantic_test.cpp
)

target_link_libraries(semantic_test PRIVATE nova_lib)

add_test(NAME SemanticTest COMMAND semantic_test)

# ----------------------------------------------------------------------------
# Execution Tests (AST, VM, C Codegen)
# ----------------------------------------------------------------------------

add_executable(nova_execution_test
    ${CMAKE_CURRENT_SOURCE_DIR}/interpreter/interpreter_test.cpp
)

target_link_libraries(nova_execution_test PRIVATE nova_lib)

add_test(NAME ExecutionTest COMMAND nova_execution_test)




