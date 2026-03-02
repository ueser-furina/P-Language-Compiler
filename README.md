# Project Assignment - Semantic Analyses Report

## Overview
This project implements the semantic analysis phase for a compiler of the `P` language. It extends the Abstract Syntax Tree (AST) constructed in the previous assignment to perform semantic checks, including type checking, scope management, and symbol definition validation. The semantic analyzer traverses the AST, constructs symbol tables for different scopes, and verifies the semantic correctness of the program according to the `P` language specifications.

## Changes Made
- Added `Symbol.hpp` and `Symbol.cpp` to implement `SymbolEntry`, `SymbolTable`, and `SymbolManager` for managing symbol scopes and properties.
- Implemented `SemanticAnalyzer` (in `SemanticAnalyzer.hpp` and `SemanticAnalyzer.cpp`) using the Visitor pattern to traverse the AST.
- Integrated symbol table dumping functionality when exiting scopes (controlled by the `&D` pseudocomment).
- Implemented error reporting using the provided `Error.hpp` and `ErrorPrinter.hpp` interfaces.

## Implementation Details

### Symbol Table Construction
The symbol table is managed by `SymbolManager`, which uses a `std::vector<SymbolTable*>` to maintain a stack of scopes. 
- A new `SymbolTable` is pushed onto the stack when the semantic analyzer visits nodes that form a scope: `ProgramNode`, `FunctionNode`, `CompoundStatementNode`, and `ForNode`.
- The scopes are popped and their contents are dumped to `stdout` (if enabled) upon exiting these nodes.
- Each `SymbolTable` maintains a list of `SymbolEntry` objects, storing information such as name, kind, level, type, and associated attributes (e.g., constant values or function signatures).
- Proper checks are strictly enforced to prevent `SymbolRedeclarationError`, taking into account specific rules like the prohibition of redeclaring loop variables.

### Type Information Propagation
Type checking is implemented using a separate stack (`m_stackOfExpression`) to simulate the bottom-up synthesis of type information during post-order traversal. Each element pushed onto the stack (`TAL` struct) carries:
- Location `sLoc`
- Type `sType` (represented as `PType`)
- Validity flag `sValid` to suppress cascading errors
- Optionally, the constant value or variable name

When a binary or unary operator is evaluated, the analyzer pops the required operands from the stack, validates their types, and pushes the resulting type back onto the stack for parent nodes to consume.

### Semantic Checks Supported (Abilities of the AST)
The AST Visitor enforces the following semantic rules:
- **Declarations:** Validates array dimensions (must be > 0), spots symbol redeclarations.
- **Variable References:** Checks if variables are declared in visible scopes, ensures they are not programs or functions, and strictly verifies array subscript indices (must be integers, handles over-subscripting).
- **Function Invocations:** Verifies the function is declared, is indeed a function, and matches the correct number of arguments. Also performs type coercion and comparison for each argument against the required parameters.
- **Expressions:** 
  - Validates operands for Arithmetic (`+`, `-`, `*`, `/`, `mod`), Boolean (`and`, `or`, `not`), and Relational (`<`, `<=`, `=`, `>=`, `>`, `<>`) operators.
  - Implements implicit type coercions between `integer` and `real` where appropriate.
- **Assignments:** Prevents assigning to arrays directly, constants, or active loop variables. Enforces type compatibility between `lvalue` and `rvalue`.
- **Control Flow statements:** 
  - Ensures conditions in `IfNode` and `WhileNode` evaluate to a boolean type.
  - Enforces strictly incremental bounds for `ForNode` loop variables.
- **I/O statements:** Checks that `PrintNode` targets and `ReadNode` targets are valid scalar types, and prevents reading into constants or loop variables.
- **Return statements:** Validates that the returned type matches the current function's signature and prevents returning values from a void context (e.g., program main).

## Error Reporting
When a semantic error is encountered, the analyzer reports it immediately via `ErrorPrinter` without crashing or halting the parsing process. If a node discovers a semantic error in its children (tracked via `sValid == false` on the expression stack), it skips further unrelated type checks to avoid cascading false-positive errors on already invalid expressions.
