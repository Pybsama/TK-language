# Diagnostics Engine

**Language:** English | [Українська](../../uk/diagnostics/diagnostics-engine.md)

---

## 1. Introduction

**Location:** `compiler/tkc_diagnostics/{diagnostic_types.hxx, diagnostics_definitions.hxx, src/diagnostic_code_generator.cxx, src/throw_diagnostic.cxx}`  
**CMake target:** `tkc_diagnostic`  
**Umbrella header:** `include/diagnostic.hxx`

This component defines compiler diagnostic metadata types, generates random 6-character alphanumeric diagnostic codes, and provides basic console formatting via `diagnostics::throw_diagnostic`.

## 2. Purpose and Responsibilities

- Enumerate compiler subsystems and severity levels.
- Bundle `(subsystem, level, object)` into `diagnostic_info` (referencing `gor::object` from `gor.hxx`).
- Generate unique-attempt diagnostic codes from `[0-9A-Z]`.
- Format and print diagnostic messages to `std::cout`.

## 3. Architecture

`tkc_diagnostics` depends on `compiler/tkc_frontend/common/sourcepos.hxx` (`SourceLocation`) and `include/gor.hxx` (`object`). No other compiler subsystem currently calls `tkc_diagnostics`.

## 4. Internal Implementation

### 4.1 Taxonomy (`diagnostic_types.hxx`)

```cpp
enum class subsystem {
    lexer,
    parser,
    semantic,
    safetifier,
    limits, // planned feature
    source_loader,
    linker,
    none // for internal errors
};

enum class level {
    error,
    warning,
    help,
    internal,
    fatal
};
```

*(Note: `ir` / `middleend` and `sair` are not listed in `enum class subsystem`; `limits` and `linker` are planned components.)*

### 4.2 Data Types (`diagnostics_definitions.hxx`)

```cpp
class diagnostic_code_gen {
public:
    static std::string generate_code();
};

static std::vector<std::string> diagnostic_codes;

struct diagnostic_info {
    subsystem subsystem;
    level level;
    object object;
};

using diagnostic = diagnostic_info;
static diagnostic_code_gen diagcode;

struct diagnostics {
    void throw_diagnostic(diagnostic diagnostic, std::string mess);
};
```

### 4.3 Code Generator (`src/diagnostic_code_generator.cxx`)

Generates a 6-character string from `0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ` using static `std::random_device` and `std::mt19937`, checking uniqueness against `diagnostic_codes`.

### 4.4 Output Formatter (`src/throw_diagnostic.cxx`)

Converts `Diagnostic.level` and `Diagnostic.subsystem` to readable strings, generates an `error_code` via `diagcode.generate_code()`, and prints:

```cpp
std::cout << '[' << Subsystem << ']: '
          << Level << ": " << mess << '\n';

if (Level != "Internal") {
    std::cout << "Line: " << Diagnostic.object.location.getLine() << '\n';
    std::cout << "Column: " << Diagnostic.object.location.getColumn() << '\n';
    std::cout << "Error code: " << error_code << '\n';
}
```

### 4.5 Verified Defects

1. **Multi-character literal bug in `src/throw_diagnostic.cxx`:** `': '` is a multi-character `int` literal rather than the string literal `": "`, so `std::cout` prints an integer value instead of `: `.
2. **Missing `return` on collision in `diagnostic_code_gen::generate_code()`:**
   ```cpp
   if (find == diagnostic_codes.end()) {
       diagnostic_codes.push_back(code);
   } else {
       diagnostic_code_gen::generate_code(); // return value discarded!
   }
   return code; // returns the colliding code instead!
   ```
3. **Header-scope `static` variables:** `static std::vector<std::string> diagnostic_codes;` and `static diagnostic_code_gen diagcode;` create separate per-TU copies in every translation unit that includes `diagnostics_definitions.hxx`, breaking cross-TU code uniqueness.
4. **Non-deterministic random codes:** Generated via `std::random_device` / `std::mt19937`, so codes cannot be matched across runs or documented as stable error IDs (e.g., `E0001`).
5. **Minor note:** `code.reserve(12)` reserves 12 bytes even though only 6 characters are generated, and `chars.size() - 1` triggers a `-Wconversion` narrowing warning.

## 5. Public API and Interfaces

- `enum class subsystem`
- `enum class level`
- `class diagnostic_code_gen` (`static std::string generate_code()`)
- `struct diagnostic_info` / `using diagnostic = diagnostic_info;`
- `struct diagnostics` (`void throw_diagnostic(diagnostic diagnostic, std::string mess)`)

## 6. Examples and Usage Scenarios

```cpp
diagnostics diag;
diag.throw_diagnostic(
    {subsystem::parser, level::error, {types::Variable, loc}},
    "Unexpected token"
);
```

*(Note: output formatting currently prints an integer for `': '` instead of `": "`.)*

## 7. Limitations

- **Multi-character literal bug** (`': '`) in `throw_diagnostic.cxx`.
- **Collision bug** in `diagnostic_code_gen::generate_code()`.
- **Per-TU `static` vector** in header instead of a single shared store.
- **No `stderr` output, source snippets, fix-it hints, or exit-code integration.**
- **Zero integration** with frontend, semantic, IR, or Safetifier.

---

**Related:** [Diagnostics Index](index.md) · [Global Object Register](../global-object-register/index.md) · [Common and Source Location](../frontend/common-and-source-location.md) · [Verified Issues](../development/verified-issues.md)
