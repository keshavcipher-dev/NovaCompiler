# Nova Programming Language — User Guide & Reference Manual

Welcome to the Nova Programming Language! This document contains complete instructions on building the toolchain, writing Nova programs, executing the compiler, and running the testing suite.

---

## Quick Start (Running from Any Directory)

If you are running the compiler from a custom folder (for example, on your Desktop), run these two commands in your PowerShell terminal to configure the environment and compile your file:

```powershell
# 1. Make sure GCC path is set so the compiler can compile your file
$env:Path = "C:\winlibs\bin;" + $env:Path

# 2. Run the compiler using its full path on your testt.nova file
C:\Users\prash\OneDrive\Desktop\Pro\NovaCompiler\build\src\novac.exe testt.nova
```

---

## 1. System Requirements & Toolchain Setup

To compile the compiler and build native Nova executables, you need:
- **C++20 Compiler**: GCC (MinGW-w64 version 10+ recommended).
- **Build System**: CMake (version 3.20+ recommended).

### Prepending WinLibs GCC (Windows Environment)
If you are using the WinLibs GCC package located at `C:\winlibs`, prepend it to your Path before executing commands:
```powershell
$env:Path = "C:\winlibs\bin;" + $env:Path
```

---

## 2. Building the Nova Compiler (`novac`)

From the root directory of the repository (`NovaCompiler`), run the following commands to configure and build the project:

```powershell
# 1. Create a build directory
mkdir build
cd build

# 2. Configure the project with CMake
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release

# 3. Build the compiler and test runners
cmake --build .
```

This creates the main compiler driver executable under:
*   `build/src/novac.exe`

---

## 3. Running the Compiler

Nova is an **AOT (Ahead-of-Time) Compiled Language**. When you run the compiler on a source file, it performs lexical analysis, parses the syntax into an AST, checks types statically, translates the AST to standard C99 code, and builds a native executable binary on your system.

### Compiling and Executing a Program
Run the compiler on a `.nova` source file:
```powershell
.\build\src\novac.exe examples\hello.nova
```

What the driver does automatically:
1.  **Translates** `hello.nova` to a temporary C file `temp_out.c`.
2.  **Invokes GCC** to compile `temp_out.c` into a native binary `out.exe` (with `-O2` optimizations).
3.  **Executes** `out.exe` natively on your machine, printing outputs directly to the console.
4.  **Cleans up** temporary compilation artifacts.

---

## 4. Nova Language Syntax Reference

Here is a complete manual of Nova syntax features with code blocks that compile out-of-the-box.

### 4.1 Native Data Types
Nova is statically type-inferred. Variables are declared using `let`:
```javascript
let integerVal = 42;            // Int
let floatVal = 3.14;            // Float
let isCool = true;              // Bool
let charVal = 'A';              // Char
let greeting = "Hello World";   // String
```

### 4.2 Variables & Scope Blocks
Variables are mutable and support standard scope blocks:
```javascript
let x = 10;
x = 20; // Assignment updates variable value

{
    let y = 30; // Block-scoped variable
    print(x + y); // Prints 50
}
// y is out of scope here; attempting to use it triggers a semantic compile error
```

### 4.3 Operators
Nova supports all standard programming operators:
*   **Arithmetic**: `+`, `-`, `*`, `/`, `%`
*   **Relational**: `==`, `!=`, `<`, `<=`, `>`, `>=`
*   **Logical**: `&&`, `||`, `!`

### 4.4 Arrays (1D & Multi-dimensional)
Arrays are statically type-checked and compiled to native pointers:
```javascript
// 1D Array Construction and Indexing
let arr = [10, 20, 30, 40];
print(arr[0]); // Prints 10
print(arr[2]); // Prints 30

// Multi-dimensional (Nested) Arrays
let matrix = [[1, 2], [3, 4]];
print(matrix[0][1]); // Prints 2
print(matrix[1][0]); // Prints 3
```

### 4.5 Control Flow (Conditionals & Loops)
```javascript
// If-Else Branching
let age = 25;
if (age >= 18) {
    print("You are an adult");
} else {
    print("You are a minor");
}

// While Loop
let counter = 0;
while (counter < 5) {
    print(counter);
    counter = counter + 1; // Prints 0, 1, 2, 3, 4
}

// For Loop
for (let i = 0; i < 5; i = i + 1) {
    print(i); // Prints 0, 1, 2, 3, 4
}
```

### 4.6 Functions & Recursion
Functions are defined using `func`. They default parameter types to `Int` and infer return types dynamically based on `return` statements:
```javascript
// Standard Function definition and Call
func add(a, b) {
    return a + b;
}
let sum = add(10, 20);
print(sum); // Prints 30

// Recursive Fibonacci Calculation
func fib(n) {
    if (n <= 1) {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}
print(fib(6)); // Prints 8 (0, 1, 1, 2, 3, 5, 8)
```

---

## 5. Running the Automated Test Suite

We use CMake's CTest suite to run our **101 test validations** covering Lexing rules, parsing syntax trees, semantic type checks, and execution targets:

```powershell
# Run all tests from the build directory
ctest --test-dir build --output-on-failure
```

If successful, you will see a summary output confirming all tests passed:
```
100% tests passed, 0 tests failed out of 4
```

---

## 6. VM Step-by-Step Diagnostics (Optional)

Although the compiler defaults to AOT native compiling, the codebase contains a **Stack-based Virtual Machine (VM)**.

To trace VM executions instruction-by-instruction:
1.  Open the file [src/VM/VM.cpp](file:///c:/Users/prash/OneDrive/Desktop/Pro/NovaCompiler/src/VM/VM.cpp).
2.  Locate and uncomment line 14:
    ```cpp
    #define DEBUG_TRACE_EXECUTION
    ```
3.  Rebuild the compiler (`cmake --build build`).
4.  Execute a program using the VM runner pipeline (e.g. by selecting VM execution drivers in `main.cpp`). This will print the active stack frame slots, opcode offsets, constant pools indices, and disassembler states directly to the console.
