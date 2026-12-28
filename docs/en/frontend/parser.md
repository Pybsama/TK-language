# Parser

**Language:** English | [Українська](../../uk/frontend/parser.md)

---

## 1. Introduction

**Location:** `compiler/tkc_frontend/parser/{parser.hxx, src/expressions.cxx, src/memory.cxx, src/statements.cxx}`  
**CMake target:** `tkc_frontend` (`compiler/tkc_frontend/CMakeLists.txt`)  
**Umbrella header:** `include/parser.hxx` *(note: includes `"tkc_frontend/parser/parser.hxx"` without `compiler/` prefix)*

`parser` is a hand-written recursive-descent parser that consumes a non-owning `std::vector<token>*` ending with `tokenType::eof`, registers declared functions, parameters, and variables in `global_object_register`, and constructs a `program` AST.

## 2. Purpose and Responsibilities

- Validate token-stream preconditions in the constructor.
- Reject unexpanded `USE`/`INC` directives.
- Parse declarations (`fn`, variable, heap-allocation), statements (`if`, `while`, `for`, `return`, block, expression), types (`ptr` depth, base type, optional `&`), and precedence-layered expressions including postfix dereference `p*`, `new T(e)`, and `delete u`.
- Register `Function`, `Parameter`, and `Variable` objects in `global_object_register` (`gor::ObjectID`).
- Enforce structural progress in `mainparse()`.

## 3. Architecture

The implementation is split into three source files:
- `src/expressions.cxx` — constructor, token navigation, type parsing (`parseType`, `isTypeStart`), assignment target check, and all expression precedence methods.
- `src/memory.cxx` — `isHeapAllocationDeclaration()`, `heapAllocationDeclaration()`, and `isPostfixDereference()`.
- `src/statements.cxx` — `expressionStatement`, `returnStatement`, `whileStatement`, `ifStatement`, `forStatement`, `statement`, `functionDeclaration`, `variableDeclaration`, `declaration`, `blockStatement`, and `mainparse`.

The constructor verifies three invariants:
1. `tokens != nullptr` (else throws `std::invalid_argument("Parser received nullptr")`).
2. `!tokens->empty()` (else throws `std::invalid_argument("Parser received empty token vector")`).
3. `tokens->back().TokenType == tokenType::eof` (else throws `std::invalid_argument("Token stream must end with EOF")`).

```mermaid
flowchart TD
    MAIN["mainparse()"] --> DECL["declaration()"]
    DECL --> DIR{"USE or INC?"}
    DIR -- Yes --> THROW["throw runtime_error"]
    DIR -- No --> HEAP{"isHeapAllocationDeclaration()"}
    HEAP -- Yes --> HDECL["heapAllocationDeclaration() (memory.cxx)"]
    HEAP -- No --> FN{"match(FNTYPE)"}
    FN -- Yes --> FDECL["functionDeclaration()"]
    FN -- No --> VAR{"isTypeStart() || check(Const)"}
    VAR -- Yes --> VDECL["variableDeclaration()"]
    VAR -- No --> STMT["statement()"]
    STMT --> IF["ifStatement"]
    STMT --> WH["whileStatement"]
    STMT --> FR["forStatement"]
    STMT --> RT["returnStatement"]
    STMT --> BL["blockStatement"]
    STMT --> EX["expressionStatement"]
```

## 4. Internal Implementation

### 4.1 Expression Precedence Chain (`src/expressions.cxx`)

`expression()` → `assignment()` → `logicalOr()` → `logicalAnd()` → `equality()` → `comparison()` → `term()` → `factor()` → `unary()` → `call()` → `primary()`.

Key details:
- **`assignment()`:** parses `logicalOr()`, checks for `=`, `+=`, `-=`, `*=`, `/=`, validates target with `isAssignmentTarget(*expr)`, and recurses right-associatively into `assignment()`.
- **`isAssignmentTarget()`:** allows `VariableExpr`, `UnaryExpr` with `tokenType::MULTIPLY`, or `groupingExpr` recursively wrapping a valid assignment target.
- **`unary()`:**
  - `new T(expr)`: parses type via `parseType()`, rejects `void` with `pointerDepth == 0` and references (`isref`), consumes `( expr )`, returns `newExpr`.
  - `delete operand`: recursively parses `unary()`, returns `delExpr`.
  - `!`, `-`, `+`, `&`, `*`: recursively parses `unary()`, returns `UnaryExpr`.
- **`call()`:** loops over `( args )` calls and postfix `*` dereferences gated by `isPostfixDereference()`.

### 4.2 Memory Helpers (`src/memory.cxx`)

- **`isHeapAllocationDeclaration()`:** checks that `tokens[current]` is `tokenType::New`, skips any `tokenType::ptr` tokens, and returns `true` iff the token after the base type is `tokenType::IDENTIFIER` (distinguishing `new int x = 42;` from `new int(42)`).
- **`heapAllocationDeclaration()`:** parses `allocatedType`, rejects `isref` and non-pointer `void`, consumes `IDENTIFIER '=' expression ';'`, **increments `allocatedType.pointerDepth` by 1**, registers `{types::Variable, name.location}` in `global_object_register`, and returns `varDeclStmt` with `isHeapAllocated = true`.
- **`isPostfixDereference()`:** returns `true` iff `tokens[current]` is `MULTIPLY` and `tokens[current + 1]` is in `{ ;, ), }, ,, eof, =, +=, -=, *=, /=, +, -, /, ==, !=, <, >, <=, >=, &&, || }`.

### 4.3 Error Handling and Complexity

- Syntax errors throw `std::runtime_error` immediately (no panic-mode recovery or synchronization).
- `mainparse()` checks `if (current == start)` after each `declaration()` to prevent infinite loops.
- `forStatement()` allows a variable declaration initializer (which consumes its own `;`), an expression initializer (explicitly consumes `;`), or empty `;`.
- **Complexity:** Linear $O(n)$ for flat statements and expressions; worst-case nesting proportional to recursion depth.

## 5. Public API and Interfaces

| Symbol | Visibility | Signature |
|---|---|---|
| `parser::parser` | Public | `parser(std::vector<token>* tokens)` |
| `parser::mainparse` | Public | `program mainparse()` |

All other helper methods (`declaration`, `statement`, `expression`, `parseType`, `isTypeStart`, `isAssignmentTarget`, `heapAllocationDeclaration`, `isHeapAllocationDeclaration`, `isPostfixDereference`) are `private`.

## 6. Examples and Usage Scenarios

```cpp
SourceLoader loader;
std::vector<token> tokens = loader.load("program.tk");
parser p(&tokens);
program ast = p.mainparse();
```

Notice that `new int value = 42;` is parsed via `heapAllocationDeclaration()` (producing `varDeclStmt` with `isHeapAllocated = true`), while `new int(42)` is parsed via `parser::unary()` (producing `newExpr`).

## 7. Limitations

- **Depends on GOR:** Linking requires `tkc_gst` (which currently has a header/implementation mismatch; see [Global Object Register](../global-object-register/index.md)).
- **No error recovery:** First syntax error aborts parsing via exception without diagnostic location.
- **No `mut` support:** `tokenType::mut` is never checked in `parseType()`, `variableDeclaration()`, or `functionDeclaration()`.
- **No `const` function parameters** (only `variableDeclaration()` accepts `Const`).
- **Postfix `*` ambiguity:** Chained postfix dereference `p**` or multiplication directly following postfix dereference `p* * 2` is not handled as postfix dereference because `MULTIPLY` is excluded from `isPostfixDereference()`.
- **Generic error message:** `consume()` always throws `"unexpected token"` without naming the expected or actual token.
- **Test link defect:** `compiler/tkc_frontend/CMakeLists.txt` links `parser_test` against the removed target `tkc_parser` instead of `tkc_frontend`.

---

**Related:** [Frontend Index](index.md) · [AST](ast.md) · [Lexer](lexer.md) · [Global Object Register](../global-object-register/index.md) · [Grammar and Syntax](../language/grammar-and-syntax.md) · [Verified Issues](../development/verified-issues.md)
