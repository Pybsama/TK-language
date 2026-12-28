# Consolidated Verified Issues

**Language:** English | [Українська](../../uk/development/verified-issues.md)

---

## 1. Introduction

This catalog consolidates **every defect verified by direct source inspection** during the documentation audit. Per project instructions, **no source-code files were modified** to fix these issues.

## 2. Build, Link, and Compile Blockers

| ID | Location | Issue |
|---|---|---|
| B-01 | `CMakeLists.txt` | Calls `add_subdirectory(compiler/tkc_frontend)` twice; calls `target_include_directories(tkc INTERFACE ...)` without defining `tkc` |
| B-02 | `tkc_ir_middleend`, `semantic`, `safetifier/state` `CMakeLists.txt` | Still link removed target `tkc_includes` |
| B-03 | `compiler/tkc_frontend/CMakeLists.txt` | Stale source paths (`source/source_loader.cxx`, `file/file.cxx`), stale test paths (`common/source/tests/...`, `tests/fixtures/...`), and `parser_test` links deleted `tkc_parser` |
| B-04 | `cmake/compiler_options.cmake` | Parameter is `tkc`, body uses undefined `${TARGET_NAME}` and hardcodes `tkc`; function is never called |
| B-05 | `compiler/tkc_frontend/lexer/lexer.hxx` | Duplicate member declaration `std::string src;` inside `class lexer` |
| B-06 | `source_loader.cxx`, `lexer/tests/test_lexer.cxx` | Call `lexer::mainlexer(source)` with 1 argument; header requires `(const std::string&, std::string)` |
| B-07 | `tkc_global_object_register/src/global_symbol_table.cxx` | Uses old names `gst::ObjectID` and `global_symbol_table_methods::` instead of `gor::ObjectID` and `GOR::` |
| B-08 | `tkc_global_object_register/global_object_register.hxx` | Non-`inline` global definition `gor_make global_object_register;` causes ODR multiple-definition errors |
| B-09 | `safetifier/cfg/engine/cfg.hxx` | Duplicate identical `inline` definitions of `cfg::worklist::push` and `cfg::worklist::empty` |
| B-10 | `include/sair.hxx`, `include/ms.hxx`, `include/parser.hxx`, `include/source.hxx` | `sair.hxx` uses stale `safetifier/sair/cfg/...`; `ms.hxx` includes `memory_state_merging.h` twice and omits `memory_state.h`; `parser.hxx` and `source.hxx` omit `compiler/` prefix |
| B-11 | `semantic/symbol/symbol.hxx`, `semantic/analyzer/analyzer.hxx` | Case-sensitive include mismatches (`../Type/type.hxx`, `Type/type.hxx`) |
| B-12 | `safetifier/cfg/engine/cfg.hxx`, `cfg.cxx`, `uaf_methods.h` | Missing explicit standard headers (`<vector>`, `<limits>`) |

## 3. Logic and Correctness Defects

| ID | Location | Issue |
|---|---|---|
| L-01 | `compiler/tkc_frontend/lexer/src/lexer.cxx` | Reversed assignment `source_name = filename;`; `tokenLocation = currentLocation();` captured only once before loop; `line`/`column`/`previous_was_CR` not reset in `mainlexer()` |
| L-02 | `compiler/tkc_frontend/common/sourcepos.hxx` | `line` and `column` lack default member initializers |
| L-03 | `tkc_global_object_register/src/global_symbol_table.cxx` | Infinite loop on ID collision: `while (find != objects.end()) { id = generate_id(); }` never updates `find` |
| L-04 | `tkc_diagnostics/src/throw_diagnostic.cxx` | Multi-character literal `': '` prints an integer instead of `": "` |
| L-05 | `tkc_diagnostics/src/diagnostic_code_generator.cxx` | On code collision, calls `generate_code()` recursively without returning its value; header-scope `static std::vector` creates per-TU copies |
| L-06 | `semantic/analyzer/variables.cxx` | Reference lifetime check (`targetLifetime > symbols.currentScopeDepth()`) is placed inside `if (!isLValue(*variable.initializer))` |
| L-07 | `semantic/analyzer/expressions.cxx` | `newExpr` rejects `ptr void` (missing `!allocatedType.isPtr`); non-ref `callExpr` argument check fails to unwrap `argumentType.valueType()` |
| L-08 | `semantic/analyzer/statements.cxx` | `returnstmt` checks `currentReturnType.kind == typekind::VOID` instead of `isVoid(currentReturnType)`, rejecting values returned from `ptr void` functions; `int&` return rejects global non-ref `int` |
| L-09 | `semantic/type/type.cxx` | `tktype::isCompatible(INVALID, INVALID)` returns `true` |
| L-10 | `ir/ir.cxx` | `verifyBlock()` has no `case IRcode::ALLOC:` or `case IRcode::FREE:`, rejecting every block with heap ops; `verifyFunction()` nests `ALLOC`/`FREE` switch inside `if (instruction.opcode == IRcode::RET)` (dead code) |
| L-11 | `safetifier/state/src/pointer.cpp` | `getPointerState()` switch omits `case AllocationState::UNKNOWN:` (so `{LIVE, UNKNOWN}` returns `VALID`); `DANGLING` check runs before `mayBeNull` |
| L-12 | `safetifier/state/src/memory_state_merging.cpp` | `mergeAllocation(UNKNOWN, LIVE)` yields `MAYBE_FREED`; `mergeAllocation(nullopt, nullopt)` leaves `id` uninitialized; one-sided keys preserved verbatim; branch `ALLOC` IDs can collide |
| L-13 | `safetifier/cfg/analysis/dataflow/solver/solver.cxx` | `oldOut` defaults to `MemoryState{}`, skipping `setExitState` on empty output blocks; `ALLOC` inside loops increments `nextAllocationId` monotonically, risking non-termination |
| L-14 | `safetifier/sair/analyses/uaf/uaf.cxx` | `analyzeInstruction` `STORE` has misplaced `{` making valid `STORE` UB; `CALL` has misplaced `{` always returning `SAFE`; `analyzeCall` returns `HAVE_UNKOWNS` for 0-argument calls |
| L-15 | `safetifier/sair/analyses/uaf/uaf_methods.h` & `uaf.cxx` | `getAllocationState(AllocationId id)` actually treats its parameter as a `VariableId` pointer lookup |

## 4. Unused / Incomplete Scaffolding

- `tokenType::mut` (tokenized, not parsed or checked)
- `VariableExpr::target` (never set or read)
- `analyzer::insideFunction`, `analyzer::loopDepth` (never read)
- `IRBuilder::nextBlockID` (never incremented or read)
- `dataflowAnalysis::transferAllocation`, `transferDeallocation`, `transferAssignment`, `transferPointerAssignment`, `transferReference` (never called by `transferInstruction`)
- `safetifier/borrow/MemoryModel/state.h` (not in CMake, no implementation)
- `FreeInfo`, `UAFDiagnostic`, `analyzeUAF::messtype` (never constructed/used)
- `cmake/compiler_options.cmake` `set_compiler_options()` (never invoked)
- `compiler/tkc_diagnostics/` (never called by any subsystem)

## 5. Previously Documented Defects Now Resolved

- `SourceLocation` / `source_location`: no longer an uninitialized reference `spos` with private constructor.
- `parser::isHeapAllocationDeclaration()`: now implemented in `parser/src/memory.cxx`.
- `SourceLoader::standardLibraryRoot()` Windows path: now uses raw string literal `R"(C:\.TKlang\tklib\stdlib)"`.
- `test_source_loader.cxx` include casing and `main.tk` fixture: `#include "source/source_loader.hxx"` is lowercase and `start;`, `middle;`, `end;` are uncommented.
- `safetifier/cfg/` `#include` paths: now match the moved `safetifier/cfg/` directory.
- `analyzeCall()` switch fallthrough: fixed with `continue;` in every case (and return type changed to `uaf_results`).
- `diagnostics::throw_diagnostic`: now implemented in `src/throw_diagnostic.cxx`.

---

**Related:** [Development Index](index.md) · [Build System](build-system.md) · [Testing](testing.md) · [Documentation Index](../index.md)
