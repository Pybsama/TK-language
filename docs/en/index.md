# TK Language Technical Documentation

**Language:** English | [Українська](../uk/index.md)

---

## 1. Introduction

This is the technical knowledge base for **TK Language** and its compiler infrastructure, **`tkc`**, written for compiler developers and repository contributors.

Every claim in this documentation is verified against the current C++20 source tree, headers, CMake build definitions, and test files in this repository. Where older design notes (`ARCHITECTURE.md`, `README.md`, `docs/examples.md`) diverge from the code, the current implementation is treated as the sole source of truth.

## 2. Repository Map

| Directory / File | Role |
|---|---|
| [`compiler/tkc_frontend/`](frontend/index.md) | Source file I/O, `SourceLocation`, `SourceLoader`, `lexer`, AST, recursive-descent `parser`, and frontend unit tests |
| [`compiler/tkc_global_object_register/`](global-object-register/index.md) | Global Object Register (GOR / legacy GST) mapping `gor::ObjectID` to `{types, SourceLocation}` |
| [`compiler/tkc_static_analysis/semantic/`](semantic/index.md) | Semantic type system, symbol model, scoped `smbTable`, AST `analyzer` |
| [`compiler/tkc_static_analysis/safetifier/`](safetifier/index.md) | Abstract `MemoryState`, `MemoryStateMerger`, `borrow/` scaffolding, `cfg/` (CFG engine, dataflow, solver), and `sair/analyses/uaf/` |
| [`compiler/tkc_ir_middleend/`](intermediate-representation/index.md) | IR data model, `IRBuilder`, `alloc_free.cxx`, structural verifier |
| [`compiler/tkc_diagnostics/`](diagnostics/index.md) | Diagnostic enums (`subsystem`, `level`), `diagnostic_info`, `diagnostic_code_gen`, `throw_diagnostic` |
| `include/` | 11 umbrella headers (`cfg.hxx`, `diagnostic.hxx`, `gor.hxx`, `ir.hxx`, `lexer.hxx`, `ms.hxx`, `parser.hxx`, `sair.hxx`, `semantic.hxx`, `source.hxx`, `uaf_analysis.hxx`) |
| `cmake/` | Shared GCC warning and optimization flags (`compiler_options.cmake`) |
| `CMakeLists.txt` | Root CMake 3.20 / C++20 project configuration |
| `eco.toml` | Project metadata and self-reported component/feature flags |

*(Note: unit tests live inside `compiler/tkc_frontend/{common,lexer,parser}/tests/`; there is no top-level `tests/` directory.)*

## 3. Verified Implementation Status

> **Important:** The repository contains modular static-library foundations and component implementations. It does **not** currently contain a compiler driver/executable, an AST-to-IR lowering pass, a code-generation backend, a complete leak-analysis pass, or a wired end-to-end compilation pipeline.

| Subsystem / Component | Verified Status | Notes |
|---|---|---|
| Frontend — Common (`file`, `sourcepos.hxx`) | Implemented | `SourceLocation` is default-constructible/copyable with `inline SourceLocation source_location;` |
| Frontend — `SourceLoader` | Implemented (with compile mismatch) | `inc`/`use` expansion; Windows path fixed to `R"(C:\.TKlang\tklib\stdlib)"`; still calls 1-arg `lexer::mainlexer(source)` |
| Frontend — `lexer` | Implemented (with defects) | Scans keywords, identifiers, numbers, strings, chars, operators, `//` comments; duplicate `std::string src;`, reversed `source_name = filename;`, `tokenLocation` set once before loop; `mut` tokenized but not parsed |
| Frontend — AST (`exprs.hxx`, `stmts.hxx`) | Implemented | `Expr` and `stmt` hierarchies with `std::unique_ptr`; `varDeclStmt`, `parameters`, `fnstmt` carry `gor::ObjectID id` |
| Frontend — `parser` | Implemented | Split across `expressions.cxx`, `memory.cxx`, `statements.cxx`; `isHeapAllocationDeclaration()` and `isPostfixDereference()` are implemented; registers declarations in `global_object_register` |
| Global Object Register (`tkc_global_object_register/`) | Initial foundation (with defects) | Header uses `gor::ObjectID`/`GOR`, but `src/global_symbol_table.cxx` still uses `gst::ObjectID`/`global_symbol_table_methods::`; non-`inline` global instance |
| Semantic — Type system (`type.hxx`, `type.cxx`) | Implemented | Recursive `Type` with `isPtr`, `isRef`, `pointeeType`, and `tktype::isCompatible` |
| Semantic — Symbols & scopes (`symbol.*`, `smb.*`) | Implemented | Stack of hash maps; tracks `scopeDepth` and `referentScopeDepth` |
| Semantic — `analyzer` | Implemented (with defects) | Validates decls, exprs, stmts, `main`, return paths; subtle bugs in `analyzeVariable` reference branch |
| IR — Data model (`ir.hxx`) | Implemented | `IRModule`, `IRFunction`, `BasicBlock`, `IRInstruction`, `IRValue`, `IRType`, `IRConst` |
| IR — `IRBuilder` (`ir.cxx`, `alloc_free.cxx`) | Implemented (with defects) | `verifyBlock` rejects `ALLOC`/`FREE`; dead `ALLOC`/`FREE` switch inside `if (RET)` in `verifyFunction` |
| Safetifier — `MemoryState` (`state/`) | Implemented | Monotonic `AllocationId`, allocation/pointer maps, `freeAllocation`, `getPointerState` |
| Safetifier — `MemoryStateMerger` | Implemented | Join over allocations and pointers, `std::optional` overloads |
| Safetifier — Borrow (`borrow/MemoryModel/state.h`) | Header scaffolding only | Defines `BorrowKind`, `BorrowInfo`, `borrowState`, `state`; not in CMake |
| Safetifier — CFG (`safetifier/cfg/`) | Implemented (with defect) | Moved out of `sair/` into `safetifier/cfg/`; duplicate `worklist` inline definitions in `cfg.hxx` |
| Safetifier — Dataflow & Solver (`safetifier/cfg/analysis/dataflow/`) | Implemented | BFS reachability, RPO, `transfer*` functions, worklist fixed-point `DataFlowSolver` |
| Safetifier — SAIR UAF (`safetifier/sair/analyses/uaf/`) | Partial (with defects) | `analyzeCall` returns `uaf_results` (switch fallthrough fixed); brace/UB bugs remain in `analyzeInstruction` `STORE` and `CALL`; no leak analyzer |
| Diagnostics (`tkc_diagnostics/`) | Initial foundation (with defects) | Added `subsystem::none`, `object` field, and `src/throw_diagnostic.cxx` (multi-char literal `': '`); collision bug in `generate_code()` |
| Limits, Temp, ODS | Planned only | Described in `README.md` and `docs/examples.md`; no implementation in `compiler/` |
| Backend / Code generation | Planned only | Not present in repository |

## 4. Navigation

### Subsystems

- [Architecture](architecture/index.md) — High-level vs actual architecture, module boundaries, data flow, repository evolution
- [Language Reference](language/index.md) — Verified EBNF grammar, implemented syntax, types, memory model, and contrast with planned features
- [Frontend](frontend/index.md) — File I/O, `SourceLocation`, `SourceLoader`, `lexer`, AST, and `parser`
- [Global Object Register](global-object-register/index.md) — `GOR`, `gor::ObjectID`, `object`, and `types`
- [Semantic Analysis](semantic/index.md) — Type system, symbol table, scopes, `analyzer`, expressions, statements, and variables
- [Intermediate Representation](intermediate-representation/index.md) — IR data model, `IRBuilder`, and IR verification
- [Safetifier and SAIR](safetifier/index.md) — Reusable memory model, state merging, borrow scaffolding, CFG engine, dataflow solver, and UAF analysis
- [Diagnostics](diagnostics/index.md) — Diagnostic taxonomy, code generator, and `throw_diagnostic`
- [Development, Build, and Tests](development/index.md) — CMake targets, compiler options, CTest suite, and consolidated verified issues

### Reference

- [Bilingual Glossary (EN ↔ UK)](glossary.md)
- [Consolidated Verified Issues](development/verified-issues.md)
- [Conceptual Language Examples (`docs/examples.md`)](../examples.md) *(note: includes planned concepts)*

## 5. Verification Methodology

All documentation pages were cross-checked directly against the repository's `.hxx`, `.h`, `.cxx`, `.cpp`, `CMakeLists.txt`, and test files. Build and test execution results are **not** asserted unless directly observed; instead, compile-time and logic defects visible in source inspection are explicitly documented with file and symbol references.

---

**Related:** [Architecture](architecture/index.md) · [Glossary](glossary.md) · [Українська версія](../uk/index.md)
