# Lexer

**Language:** English | [Українська](../../uk/frontend/lexer.md)

---

## 1. Introduction

**Location:** `compiler/tkc_frontend/lexer/`  
**CMake target:** `tkc_frontend` (`compiler/tkc_frontend/CMakeLists.txt`)  
**Umbrella header:** `include/lexer.hxx`

The lexer performs single-pass character scanning over a `std::string` and produces a `std::vector<token>` ending with `tokenType::eof`.

## 2. Purpose and Responsibilities

- Classify keywords, identifiers, integer/float literals, string/character literals, operators, and punctuation.
- Skip ASCII whitespace and `//` single-line comments.
- Track `line`, `column`, and `filename` across `\r`, `\n`, and `\r\n` line endings.
- Emit `tokenType::invalid` tokens for unrecognized characters or malformed literals rather than throwing exceptions.

## 3. Architecture

Implementation is split across three translation units:

| File | Responsibility |
|---|---|
| `tokens.hxx` | Defines `enum class tokenType` (54 enumerators) |
| `lexer.hxx` | Defines `struct token` (with `SourceLocation`) and `class lexer` |
| `src/lexer.cxx` | Main loop (`mainlexer`, `getFileLexer`), cursor & position helpers (`advance`, `peek`, `match`, `currentLocation`), whitespace/comments, `readNumber`, `readstr`, `readchar` |
| `src/read_identifiers.cxx` | `readIdentifier()` and keyword dispatch chain (21 keywords) |
| `src/read_operators.cxx` | `readOperator(char)` covering 1- and 2-character operators and punctuation |

```mermaid
flowchart TD
    START["mainlexer(source, source_name)"] --> LOOP{"current < src.size()"}
    LOOP -- "//" --> CMT["skipcomment()"] --> LOOP
    LOOP -- "isspace" --> WS["advance() + skipWhitespace()"] --> LOOP
    LOOP -- "isalpha or '_'" --> ID["readIdentifier()"] --> ADD["addToken()"] --> LOOP
    LOOP -- "isdigit" --> NUM["readNumber()"] --> ADD
    LOOP -- "'\"'" --> STR["readstr()"] --> ADD
    LOOP -- "'\\''" --> CHR["readchar()"] --> ADD
    LOOP -- Other --> OP["readOperator()"] --> ADD
    LOOP -- End --> EOF["addToken(eof, \"\")"]
```

## 4. Internal Implementation

### 4.1 Keyword Mapping (`read_identifiers.cxx`)

Identifier characters satisfy `std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_'`, starting with `std::isalpha(...) || peek() == '_'`.

| Lexeme | `tokenType` | Lexeme | `tokenType` | Lexeme | `tokenType` |
|---|---|---|---|---|---|
| `if` | `IF` | `int` | `INTEGERTYPE` | `false` | `FALSE` |
| `for` | `FOR` | `const` | `Const` | `use` | `USE` |
| `else` | `ELSE` | `char` | `CHARTYPE` | `inc` | `INC` |
| `nullptr` | `NULLPTR` | `float` | `FLOATTYPE` | `ptr` | `ptr` |
| `while` | `WHILE` | `return` | `Return` | `new` | `New` |
| `bool` | `BOOLTYPE` | `fn` | `FNTYPE` | `delete` | `Delete` |
| `void` | `VOIDTYPE` | `true` | `TRUE` | `mut` | `mut` |

Any other identifier yields `tokenType::IDENTIFIER`. Note that `mut` is tokenized here but is not handled by `parser` or `semantic`.

### 4.2 Numeric Literals (`readNumber`)

- Reads one or more ASCII digits.
- Consumes a fractional part **only** when `.` is immediately followed by an ASCII digit (`isdigit(src[current + 1])`), emitting `FLOAT_LITERAL`; otherwise emits `INTEGER_LITERAL` and leaves `.` for the next iteration (where `readOperator` emits `invalid`).
- No hexadecimal, binary, octal, suffix (`f`/`u`), or scientific notation (`1e5`) is supported.

### 4.3 String Literals (`readstr`)

- Consumes opening `"`.
- Stops with `tokenType::invalid` on `\n` or EOF before closing `"`.
- Handles `\` by toggling an `escaped` flag so the immediately following character is skipped (allowing `\"` and `\\` without closing early).

### 4.4 Character Literals (`readchar`)

- Consumes opening `'`.
- Marks `valid = false` if at EOF, `\n`, or immediate `'` (empty `''`).
- If the character is `\`, accepts only `\n`, `\t`, `\r`, `\0`, `\'`, or `\\`; other escape letters set `valid = false`.
- Calls `match('\'')` for closing quote. If missing, marks `valid = false` and consumes characters until `\n`, `'`, or EOF.
- Emits `CHAR_LITERAL` when `valid`, else `invalid`.

### 4.5 Operators and Punctuation (`read_operators.cxx`)

| Input | Token | Input | Token |
|---|---|---|---|
| `=` / `==` | `ASSIGN` / `EQUAL` | `<` / `<=` | `LESS` / `LESSEQUAL` |
| `+` / `+=` | `PLUS` / `PLUSASSIGN` | `>` / `>=` | `GREATER` / `GREATEREQUAL` |
| `-` / `-=` | `MINUS` / `MINUSASSIGN` | `&&` / `&` | `AND` / `ref` |
| `*` / `*=` | `MULTIPLY` / `MULTIPLYASSIGN` | `\|\|` / `\|` | `OR` / `invalid` |
| `/` / `/=` | `DIVIDE` / `DIVIDEASSIGN` | `::` / `:` | `scope` / `invalid` |
| `!` / `!=` | `NOT` / `NOTEQUAL` | `;` `,` `(` `)` `{` `}` | `semicolon`, `comma`, `leftparen`, `rightparen`, `leftbrace`, `rightbrace` |

All other single characters return `tokenType::invalid`.

### 4.6 Verified Defects in `lexer`

1. **Duplicate member declaration:** `lexer.hxx` declares `std::string src;` **twice** inside `class lexer` (compile error).
2. **Reversed assignment in `mainlexer()`:** Writes `source_name = filename;` instead of `filename = std::move(source_name);`, so `this->filename` remains empty.
3. **Stale `tokenLocation`:** `tokenLocation = currentLocation();` is captured **once** before the scanning loop instead of before each token, so every token receives the starting location (line 1, column 1).
4. **Line/column not reset on reuse:** `mainlexer()` resets `source_location` to `(1, 1)` but does **not** reset `this->line`, `this->column`, or `this->previous_was_CR`.
5. **Caller signature mismatch:** `SourceLoader::expandFile()` and `lexer/tests/test_lexer.cxx` still call `mainlexer(source)` with 1 argument instead of 2.

## 5. Public API and Interfaces

| Symbol | File | Description |
|---|---|---|
| `enum class tokenType` | `tokens.hxx` | Token kind enum (mixed naming: `IF`, `Const`, `Return`, `New`, `Delete`, `ptr`, `mut`, `ref`, `semicolon`, `eof`) |
| `struct token` | `lexer.hxx` | `{ tokenType TokenType; std::string lexeme; SourceLocation location; }` |
| `lexer::mainlexer` | `lexer.hxx` | `std::vector<token> mainlexer(const std::string& source, std::string source_name)` |
| `lexer::getFileLexer` | `lexer.hxx` | Reads file via `file::readFile` then calls `mainlexer(source, path)` |

## 6. Examples and Usage Scenarios

```cpp
lexer scanner;
auto tokens = scanner.mainlexer("fn int main() { return 0; }", "example.tk");
```

See `compiler/tkc_frontend/lexer/tests/test_lexer.cxx` for the 14 test cases covering keywords, identifiers, numbers, operators, strings, chars, comments, invalid tokens, empty input, and lexer reuse.

## 7. Limitations

- **Duplicate `std::string src;`** in `lexer.hxx` prevents compilation.
- **Per-token `SourceLocation` bugs** (reversed assignment, captured once before loop, not reset on reuse).
- **No block comments (`/* ... */`).**
- **No `string` type keyword, no `%`, no `++`/`--`, no bitwise operators, no brackets `[]` or dot `.`.**
- **Unnecessary include:** `lexer.hxx` includes `tkc_global_object_register/global_object_register.hxx` even though `lexer` does not use GOR.
- **No escape validation inside `readstr()`.**

---

**Related:** [Frontend Index](index.md) · [SourceLoader](source-loader.md) · [Parser](parser.md) · [Grammar and Syntax](../language/grammar-and-syntax.md) · [Testing](../development/testing.md) · [Verified Issues](../development/verified-issues.md)
