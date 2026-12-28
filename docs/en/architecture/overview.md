# Architectural Overview

**Language:** English | [Українська](../../uk/architecture/overview.md)

---

## 1. Introduction

`tkc` is structured as a modular C++20 compiler library tree divided into five top-level directories under `compiler/`:

- `compiler/tkc_frontend/` — source acquisition, tokenization, AST definitions, recursive-descent parsing, and frontend unit tests.
- `compiler/tkc_global_object_register/` — Global Object Register (GOR / legacy GST) mapping `gor::ObjectID` to `{types, SourceLocation}`.
- `compiler/tkc_static_analysis/` — AST-level semantic analysis (`semantic/`) and static memory-safety infrastructure (`safetifier/`, containing `state/`, `borrow/`, `cfg/`, and `sair/`).
- `compiler/tkc_ir_middleend/` — representation-independent intermediate representation (`ir/`).
- `compiler/tkc_diagnostics/` — shared diagnostic metadata, random diagnostic code generation, and console output formatting.

## 2. Purpose and Responsibilities

The architecture aims to enforce clear representation boundaries:

1. **Source text → Tokens:** handled by `file`, `SourceLoader`, and `lexer`.
2. **Tokens → AST:** handled by `parser` producing `program`, `stmt`, and `Expr` nodes while registering declarations in `global_object_register`.
3. **AST validation:** handled by `semantic` (`analyzer`, `Type`, `symbol`, `smbTable`).
4. **IR representation:** handled by `tkc_ir_middleend` (`IRModule`, `IRFunction`, `BasicBlock`, `IRInstruction`, `IRBuilder`).
5. **Memory-safety analysis:** handled by `safetifier/state` (reusable abstract memory model), `safetifier/cfg` (CFG/dataflow/solver), and `safetifier/sair/analyses/uaf` (UAF checks).
6. **Diagnostics:** scaffolded in `tkc_diagnostics` (`throw_diagnostic.cxx` and `diagnostic_code_generator.cxx`).

## 3. Architecture

### 3.1 Verified Implemented Component Graph

Solid arrows represent verified `#include` or type-level dependencies in the current source tree. Dashed arrows represent **absent** pipeline stages that are **not** implemented.

```mermaid
flowchart TD
    SPOS["common/sourcepos.hxx (SourceLocation / source_location)"] --> FILE["common/file (file)"]
    SPOS --> LEX["lexer (lexer, token, tokenType)"]
    SPOS --> GOR["tkc_global_object_register (GOR, gor::ObjectID, object)"]
    GOR --> DIAG["tkc_diagnostics"]
    GOR --> AST["ast (Expr, stmt, typeinfo, program)"]
    GOR --> PARSER["parser (parser)"]
    FILE --> SL["common/source (SourceLoader)"]
    LEX --> SL
    LEX --> AST
    LEX --> PARSER
    AST --> PARSER
    AST --> SEM["semantic (analyzer, Type, symbol, smbTable)"]
    IR["tkc_ir_middleend (IRModule, IRFunction, IRBuilder)"] --> SAIR_CFG["safetifier/cfg"]
    STATE["safetifier/state (MemoryState, MemoryStateMerger)"] --> SAIR_CFG
    STATE --> BORROW["safetifier/borrow/MemoryModel/state.h (header only)"]
    IR --> SAIR_UAF["safetifier/sair/analyses/uaf (analyzeUAF)"]
    STATE --> SAIR_UAF
    SAIR_CFG --> SAIR_UAF

    SEM -. "NOT IMPLEMENTED: AST→IR lowering" .-> IR
    SAIR_UAF -. "NOT IMPLEMENTED: backend / codegen" .-> BACKEND["Target Backend (planned)"]
```

### 3.2 Separation Between Safetifier and SAIR

- **Safetifier** (`compiler/tkc_static_analysis/safetifier/`) is the reusable memory-safety analysis library providing abstract memory state (`state/`), state merging, borrow scaffolding (`borrow/`), and the CFG/dataflow engine (`cfg/`).
- **SAIR** (*Semantic Analysis for Intermediate Representation*, `safetifier/sair/`) holds IR-specific analysis passes — currently `sair/analyses/uaf/`.

## 4. Internal Implementation

### 4.1 Representation Independence

TK Language maintains **three distinct type representations** with no automatic coupling:

| Layer | Type representation | Location |
|---|---|---|
| AST (syntactic) | `struct typeinfo { token baseType; unsigned pointerDepth; bool isref; }` | `compiler/tkc_frontend/ast/exprs.hxx` |
| Semantic | `struct Type { typekind kind; bool isPtr; bool isRef; std::shared_ptr<Type> pointeeType; }` | `compiler/tkc_static_analysis/semantic/type/type.hxx` |
| IR | `enum class IRType { VOID, I8, I16, I32, I64, F32, F64, PTR }` | `compiler/tkc_ir_middleend/ir/ir.hxx` |

Conversion from `typeinfo` to `Type` is implemented by `analyzer::resolvetype()`. Conversion from `Type` to `IRType` is **not** implemented because AST-to-IR lowering does not exist yet.

### 4.2 Ownership Model Across Subsystems

| Component | Ownership pattern | Risk / Invariant |
|---|---|---|
| AST (`Expr`, `stmt`, `program`) | Exclusive ownership via `std::unique_ptr` (`ExprPtr`, `stmtptr`) | Safe tree destruction; declarations store `gor::ObjectID` |
| `parser` | Non-owning `std::vector<token>* tokens` | Caller must keep token vector alive during `mainparse()` |
| `Type` | Shared ownership via `std::shared_ptr<Type> pointeeType` | Immutable-by-value usage; recursive equality and stringification |
| `GOR` (`global_object_register`) | Non-`inline` global instance in header | **Defect:** ODR violation across multiple TUs; header/source name mismatch |
| `IRBuilder` | Non-owning `IRModule* module` | Caller must keep `IRModule` alive and avoid dangling pointers |
| `cfg::control_flow_graph` | Non-owning `const IRFunction* function` | `function` and its `blocks` must outlive the CFG and must not be reallocated |
| `analyzeUAF` | Non-owning mutable reference `MemoryState& memory` | Caller must keep `MemoryState` alive; some methods ignore `this->memory` and take an explicit `const MemoryState&` parameter |
| `SourceLocation` | Global `inline SourceLocation source_location;` | Default-constructible/copyable; `line`/`column` lack default initializers |

## 5. Public API and Interfaces

Top-level umbrella headers under `include/` (11 files):

- `include/cfg.hxx` → `safetifier/cfg/...`
- `include/diagnostic.hxx` → `tkc_diagnostics/{diagnostics_definitions,diagnostic_types}.hxx`
- `include/gor.hxx` → `tkc_global_object_register/{global_object_register,types}.hxx`
- `include/ir.hxx` → `tkc_ir_middleend/ir/{ir,ir_methods}.hxx`
- `include/lexer.hxx` → `tkc_frontend/lexer/{lexer,tokens}.hxx`
- `include/ms.hxx` → `memory_state_merging.h` *(defect: included twice, omits `memory_state.h`)*
- `include/parser.hxx` → `tkc_frontend/parser/parser.hxx` *(omits `compiler/` prefix)*
- `include/sair.hxx` → stale `safetifier/sair/cfg/...` + `sair/analyses/uaf/...`
- `include/semantic.hxx` → `semantic/{analyzer,type,symboltable,symbol}/...`
- `include/source.hxx` → `tkc_frontend/common/{file,source}/...` *(omits `compiler/` prefix)*
- `include/uaf_analysis.hxx` → `safetifier/sair/analyses/uaf/{uaf_state,uaf_methods}.*`

## 6. Examples and Usage Scenarios

Because there is no `main()` compiler driver executable in the repository, subsystems are currently invoked directly as libraries (as shown in `compiler/tkc_frontend/{common,lexer,parser}/tests/`). See [Data Flow and Pipeline](data-flow-and-pipeline.md) for the exact programmatic hand-off between stages.

## 7. Limitations

- **No compiler driver:** There is no CLI binary (`tkc`) connecting the stages.
- **No AST→IR lowering:** `tkc_frontend` / `semantic` and `tkc_ir_middleend` are completely disconnected.
- **No diagnostics integration:** Frontend, semantic analyzer, IR builder, and SAIR report errors via `std::cerr` or C++ exceptions rather than `tkc_diagnostics`.
- **No backend:** Target code generation (x86_64, ARM64) does not exist.
- **Build-system drift:** See [Build System](../development/build-system.md) and [Verified Issues](../development/verified-issues.md).

---

**Related:** [Architecture Index](index.md) · [Data Flow and Pipeline](data-flow-and-pipeline.md) · [Repository Evolution](repository-evolution.md) · [Verified Issues](../development/verified-issues.md)
