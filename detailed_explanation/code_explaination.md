Python to C++ Transpiler

This program functions as a Source-to-Source Compiler (Transpiler) that parses Python source code and generates valid, equivalent C++17 code. It processes the input line-by-line, inferring data types, managing Python's indentation-based scope via stacks, and mapping Python syntax (like print, input, and lists) to C++ equivalents (like cout, cin, and vectors).

How to Use:

    Setup Input

        Save your Python script into a file named python_code.txt.

        Ensure the code follows strict formatting rules (indentation is critical).

    Execution

        Compile and run the transpiler code.

        The program will read python_code.txt and generate a new file named cpp_code.txt.

    Compilation

        The output file cpp_code.txt contains the translated C++ code. You can now compile and run this generated file using a C++ compiler (e.g., g++).

Code Structure

The main driver uses a Two-Pass Strategy:

    First Pass: Scans the file specifically to identify and write function and class definitions to the top of the output file.

    Second Pass: Resets the file reader and translates the main executable logic inside the C++ main() function.

Code Details

    *remSpace(char str):**

        Trims whitespace (spaces, tabs, newlines) from the beginning and end of a string to ensure clean processing of tokens.

    Stack Management Functions (push, pop, peek):

        Manage the blockStack and blockTypeStack. These are used to track indentation levels and determine when to close C++ blocks (adding } or };) when indentation decreases.

    findType(char value, char resultType):**

        Analyzes a literal value or variable name to determine its C++ type (int, double, string, bool, or vector). It handles complex parsing, such as detecting if a string represents a map or a list.

    detVecType(char listContent, char resultType):**

        Parses the content of a Python list (e.g., [1, 2, 3]) to determine the template type for the C++ vector (e.g., vector<int> vs vector<string>).

    *handleVariables(char line):**

        Parses assignment lines (e.g., x = 5). It checks if a variable is new or existing using findVariable. If a variable is redeclared with a different type, it renames the variable (e.g., x_1) to prevent C++ type errors.

    *printingLogic(char s):**

        Converts Python's print() to C++ cout. It handles variable insertion, string literals, and calls template functions (printVector, printMap) for complex data structures.

    *inputLogic(char line):**

        Detects Python input casting like int(input()) and generates the corresponding variable declaration and cin statement.

    Control Flow Functions:

        conditionalLogic: Maps if, elif, and else to if, else if, and else.

        forLogic: Converts for i in range() to standard C++ loops and for x in list to C++ range-based for loops.

        whileLogic: Translates while conditions.

    functionLogic & classLogic:

        Parses def and class keywords to generate C++ function headers (using auto return types) and class structures.

Variables meaning:

    f: The input file stream reading from "python_code.txt".

    g: The output file stream writing to "cpp_code.txt".

    variables[100][100]: A symbol table storing the names of all declared variables.

    types[100][100]: A parallel array to variables storing the C++ data type (e.g., "int", "vector<int>") for each variable.

    varCount: Integer tracking the total number of variables currently declared in the symbol table.

    blockStack[100]: Stores the indentation level (number of spaces) for nested blocks.

    blockTypeStack[100]: Stores the type of the current block (0 for normal blocks like loops/ifs, 1 for classes) to ensure correct closing syntax.

    currentIndent / previousIndent: Integers used to detect changes in indentation line-by-line to trigger block opening or closing.