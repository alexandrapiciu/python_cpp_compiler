# Python to C++ Transpiler

A Source-to-Source Compiler (Transpiler) built in C++ that converts Python source code into valid, equivalent C++17 code. 

## Features
- **Type Inference:** Automatically detects data types (int, double, string, bool, vector) from Python assignments.
- **Scope Management:** Uses stack-based indentation tracking to map Python's whitespace scope to C++ curly braces `{}`.
- **Data Structure Mapping:** Converts Python lists and maps to C++ `std::vector` and `std::map`.
- **Two-Pass Compilation:** Ensures function and class definitions are hoisted to the top of the C++ file for proper compilation.
- **Variable Safety:** Automatically renames variables (e.g., `x_1`) if they are redeclared with a different type, preventing C++ compilation errors.

## Supported Syntax
- Control Flow: `if`, `elif`, `else`, `while`, and `for` (including `range` and range-based loops).
- I/O: `print()` and `input()` (with casting).
- Definitions: `def` (functions) and `class` structures.
- Data Types: Standard literals and Lists.

## How to Use

### 1. Setup Input
Save your Python script into a file named `python_code.txt` in the root directory.

### 2. Execution
Compile and run the transpiler. The program will generate a new file named `cpp_code.txt`.
```bash
g++ transpiler.cpp -o transpiler
./transpiler