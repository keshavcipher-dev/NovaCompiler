# Nova Programming Language

<p align="center">
  <strong>A modern statically-typed programming language with its own compiler/interpreter.</strong>
</p>

<p align="center">
  <img alt="C++" src="https://img.shields.io/badge/C%2B%2B-20-blue?logo=c%2B%2B">
  <img alt="CMake" src="https://img.shields.io/badge/CMake-3.20+-green?logo=cmake">
  <img alt="License" src="https://img.shields.io/badge/License-MIT-yellow">
  <img alt="Tests" src="https://img.shields.io/badge/Tests-101%20Passed-brightgreen">
  <img alt="Phase" src="https://img.shields.io/badge/Phase-7%2F7-brightgreen">
</p>

<p align="center">
  <img src="screenshots/compiler_pipeline.png" width="48%" alt="Compiler Architecture Pipeline" />
  <img src="screenshots/terminal_execution.png" width="48%" alt="Terminal Execution Preview" />
</p>

---

## About

Nova is a handcrafted compiler/interpreter built from scratch in **modern C++20**. No parser generators. No third-party libraries. Every component — from the lexer to the interpreter — is written by hand, demonstrating deep understanding of compiler design, data structures, and algorithms.

### What This Project Demonstrates

| Area | Details |
|------|---------|
| **Compiler Design** | Hand-written lexer with single-character lookahead |
| **Data Structures** | Hash maps (keyword lookup), vectors (token streams), line-offset indexes |
| **Algorithms** | O(n) scanning, O(1) line lookup via precomputed offset table |
| **OOP** | Class hierarchies, encapsulation, const correctness, move semantics |
| **Error Handling** | Clang-style diagnostics with source context and caret underlines |
| **Software Architecture** | Modular design with header/source separation, CMake build system |
| **Design Patterns** | Factory Method (SourceFile), Service (ErrorReporter), Value Object (Token) |

---

## Language Features

```javascript
// Variables with type inference
let age = 20;
let pi = 3.14;
let name = "John";
let flag = true;

// Arithmetic, comparison, and logical operators
let result = (10 + 20) * 3 / 2;
let isValid = age > 18 && flag == true;

// Control flow
if (age > 18) {
    print("Adult");
} else {
    print("Minor");
}

// Loops
while (x < 10) {
    x = x + 1;
}

for (let i = 0; i < 10; i = i + 1) {
    print(i);
}

// Functions with recursion
func fibonacci(n) {
    if (n <= 1) { return n; }
    return fibonacci(n - 1) + fibonacci(n - 2);
}

// Arrays
let arr = [1, 2, 3, 4, 5];
print(arr[2]);
```

---

## Project Structure

```
NovaCompiler/
├── CMakeLists.txt              # Root build configuration
├── README.md
├── LICENSE                     # MIT
├── include/
│   └── Nova/
│       ├── Lexer/
│       │   ├── Token.hpp       # TokenType enum + Token struct
│       │   └── Lexer.hpp       # Lexer class declaration
│       └── Utils/
│           ├── SourceLocation.hpp
│           ├── SourceFile.hpp
│           └── ErrorReporter.hpp
├── src/
│   ├── CMakeLists.txt
│   ├── main.cpp                # CLI entry point
│   ├── Lexer/
│   │   └── Lexer.cpp           # Full lexer implementation
│   └── Utils/
│       ├── SourceFile.cpp
│       └── ErrorReporter.cpp
├── tests/
│   ├── CMakeLists.txt
│   └── lexer/
│       └── lexer_test.cpp      # 46 unit tests
└── examples/
    ├── hello.nova              # Feature showcase
    └── errors.nova             # Error handling demo
```

---

## Build & Run

### Prerequisites

- **C++ Compiler**: GCC 13+ or Clang 16+ (C++20 required)
- **CMake**: 3.20+
- **Make**: GNU Make or Ninja

### Build

```bash
# Configure
cmake -S . -B build -G "MinGW Makefiles"

# Build
cmake --build build

# Run tests
./build/tests/lexer_test

# Run the compiler
./build/src/novac examples/hello.nova
```

### Example Output

```
╔══════════════════════════════════════╗
║       Nova Compiler v0.1.0           ║
║       Phase 1: Lexical Analysis      ║
╚══════════════════════════════════════╝

Type                Lexeme              Location
--------------------------------------------------
Let                 let                 1:1
Identifier          age                 1:5
Equal               =                   1:9
IntegerLiteral      20                  1:11
Semicolon           ;                   1:13
Eof                                     2:1

Tokens: 6
Lexing completed successfully.
```

### Error Reporting

Nova produces professional, Clang-style error messages:

```
example.nova:11:12: error: unexpected character '@'

    let x = 42 @ 10;
               ^

example.nova:14:14: error: unexpected character '&', did you mean '&&'?

    let y = true & false;
                 ^
```

---

## Architecture

```
Source Code (.nova)
       │
       ▼
┌─────────────┐     ┌──────────────┐
│   Lexer     │────▶│ Token Stream │
│  (Phase 1)  │     │              │
└─────────────┘     └──────┬───────┘
                           │
                           ▼
                ┌─────────────────┐     ┌───────┐
                │     Parser      │────▶│  AST  │
                │    (Phase 2)    │     │       │
                └─────────────────┘     └───┬───┘
                                            │
                                            ▼
                                ┌───────────────────┐
                                │ Semantic Analyzer  │
                                │     (Phase 4)      │
                                └─────────┬─────────┘
                                          │
                                ┌─────────┴─────────┐
                                ▼                   ▼
                        ┌──────────────┐   ┌──────────────┐
                        │ Interpreter  │   │   CodeGen    │
                        │  (Phase 5)   │   │  (Phase 6)   │
                        └──────────────┘   └──────────────┘
```

---

## Compiler Phases

| Phase | Component | Status | Description |
|-------|-----------|--------|-------------|
| 1 | **Lexer** | ✅ Complete | Tokenizes source code into a token stream |
| 2 | **Parser** | ✅ Complete | Recursive descent parser producing an AST |
| 3 | **AST** | ✅ Complete | Abstract Syntax Tree node hierarchy |
| 4 | **Semantic Analyzer** | ✅ Complete | Static type checking, scope resolution, and symbol tables |
| 5 | **Interpreter** | ✅ Complete | Dynamic tree-walking interpreter execution |
| 6 | **VM CodeGen & VM** | ✅ Complete | Dynamic stack-based VM and custom disassembler |
| 7 | **Native AOT Codegen** | ✅ Complete | AOT compiler generating native executables via C/GCC |

---

## Testing

**101 unit tests** providing complete coverage:

- **Lexer Tests (46)**: Keywords, identifiers, numeric, character, string literals with escapes, comments nesting, source line:column tracking.
- **Parser Tests (16)**: Expressions Pratt precedence climbing, let bindings, blocks scopes, loop constructs, functions.
- **Semantic Analyzer Tests (17)**: Symbol table scoping, variable shadowing, operator type compatibility, return validations.
- **Differential Execution Tests (22)**: Triple-target differential validations (AST walking vs Bytecode VM vs Native C Codegen) asserting identical stdout prints for math, control flow loops, recursion, and multi-dimensional arrays.

---

## License

MIT License — see [LICENSE](LICENSE) for details.

---

## Contributing

Contributions are welcome! Please:

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

---

<p align="center">
  Built with ❤️ and C++20
</p>
