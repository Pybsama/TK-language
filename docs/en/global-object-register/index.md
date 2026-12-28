# Global Object Register (GOR)

**Language:** English | [Українська](../../uk/global-object-register/index.md)

---

## 1. Introduction

**Location:** `compiler/tkc_global_object_register/{types.hxx, global_object_register.hxx, src/global_symbol_table.cxx}`  
**CMake target:** `tkc_gst` (`compiler/tkc_global_object_register/CMakeLists.txt`)  
**Umbrella header:** `include/gor.hxx`

The **Global Object Register (GOR)** — originally named *Global Symbol Table (GST)* in comments and implementation — is a compiler-wide registry mapping 64-bit random `gor::ObjectID` values to lightweight object records (`types` kind + `SourceLocation`).

## 2. Purpose and Responsibilities

- Assign unique `gor::ObjectID` (`uint64_t`) identifiers to declared AST entities (`fnstmt`, `parameters`, `varDeclStmt`).
- Store each registered object's kind (`types`) and `SourceLocation` for downstream subsystems such as `tkc_diagnostics`.
- Expose lookup helpers (`get_location`, `find_object`, `get_object`).

## 3. Architecture

- Depends on `compiler/tkc_frontend/common/sourcepos.hxx` (`SourceLocation`).
- Included by:
  - `compiler/tkc_frontend/ast/stmts.hxx` (via `gor.hxx`)
  - `compiler/tkc_frontend/lexer/lexer.hxx` (direct header include)
  - `compiler/tkc_frontend/parser/src/statements.cxx` and `src/memory.cxx` (calls `global_object_register.add_object(...)`)
  - `compiler/tkc_diagnostics/diagnostics_definitions.hxx` (via `gor.hxx`, embeds `object` inside `diagnostic_info`)

## 4. Internal Implementation

### 4.1 Object Kinds (`types.hxx`)

```cpp
enum class types {
    Variable,
    Function,
    Parameter,
    methos, // typo in source for "method"
    field
};
```

### 4.2 Registry Declaration (`global_object_register.hxx`)

```cpp
namespace gor {
    using ObjectID = uint64_t;
};

struct object {
    types type;
    SourceLocation location;
};

class GOR {
private:
    std::map<gor::ObjectID, object> objects;

public:
    std::optional<SourceLocation> get_location(gor::ObjectID id) const;
    gor::ObjectID add_object(object obj);
    bool find_object(gor::ObjectID id);
    const std::optional<object> get_object(gor::ObjectID id);
};

using gor_make = GOR;
gor_make global_object_register;
```

### 4.3 ID Generation & Lookup (`src/global_symbol_table.cxx`)

Uses a static `std::random_device` and `std::mt19937_64` to generate 64-bit random IDs, inserting into `std::map<gor::ObjectID, object>`.

### 4.4 Verified Compile and Logic Defects

1. **Header/implementation name mismatch:** `src/global_symbol_table.cxx` defines methods using the old names `gst::ObjectID` and `global_symbol_table_methods::` instead of `gor::ObjectID` and `GOR::`. As a result, `tkc_gst` cannot compile against `global_object_register.hxx`.
2. **Non-`inline` global variable in header:** `gor_make global_object_register;` in `global_object_register.hxx` lacks `inline` or `extern`, causing multiple-definition linker errors (ODR violation) whenever included in more than one translation unit.
3. **Infinite loop on ID collision:** In `add_object()`, `while (find != objects.end()) { id = generate_id(); }` never updates the iterator `find` inside the loop body.
4. **Enum spelling typo:** `types::methos` instead of `method`.
5. **Non-deterministic random IDs:** Generated with `std::random_device` / `std::mt19937_64`, so IDs vary across runs.
6. **Unused return values / minor API quirks:** `find_object` and `get_object` are non-`const`; `get_object` returns `const std::optional<object>` by value; `auto it = objects.emplace(...)` is unused.
7. **Unused include path mismatch:** `global_object_register.hxx` includes `"tkc_frontend/common/sourcepos.hxx"` (expects `compiler/` on include path), while `src/global_symbol_table.cxx` includes `"tkc_global_object_register/..."`.

## 5. Public API and Interfaces

| Symbol | File | Description |
|---|---|---|
| `enum class types` | `types.hxx` | `Variable`, `Function`, `Parameter`, `methos`, `field` |
| `gor::ObjectID` | `global_object_register.hxx` | `using ObjectID = uint64_t;` |
| `struct object` | `global_object_register.hxx` | `{ types type; SourceLocation location; }` |
| `class GOR` | `global_object_register.hxx` | `get_location`, `add_object`, `find_object`, `get_object` |
| `gor_make` | `global_object_register.hxx` | Alias for `GOR` |
| `global_object_register` | `global_object_register.hxx` | Global registry instance *(non-`inline` ODR hazard)* |

## 6. Examples and Usage Scenarios

As called by `parser/src/statements.cxx` and `parser/src/memory.cxx`:

```cpp
function->id = global_object_register.add_object({types::Function, name.location});
varDecl->id  = global_object_register.add_object({types::Variable, name.location});
```

## 7. Limitations

- **Uncompilable as-is** due to `gst::ObjectID` / `global_symbol_table_methods::` mismatch in `src/global_symbol_table.cxx`.
- **ODR violation** from non-`inline` `global_object_register` definition in header.
- **No `delete`/cleanup API** and no thread safety.
- **No unit tests** for GOR in the repository.

---

**Related:** [Documentation Index](../index.md) · [AST](../frontend/ast.md) · [Parser](../frontend/parser.md) · [Diagnostics Engine](../diagnostics/diagnostics-engine.md) · [Verified Issues](../development/verified-issues.md)
