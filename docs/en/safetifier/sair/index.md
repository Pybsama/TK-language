# SAIR — Semantic Analysis for Intermediate Representation

**Language:** English | [Українська](../../../uk/safetifier/sair/index.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/sair/` (analyses) and `compiler/tkc_static_analysis/safetifier/cfg/` (CFG & dataflow engine)  
**Umbrella headers:** `include/cfg.hxx`, `include/uaf_analysis.hxx`, `include/sair.hxx` *(note: `sair.hxx` still uses stale `safetifier/sair/cfg/...` paths)*  
**CMake target:** `tkc_safetifier` (`compiler/tkc_static_analysis/safetifier/CMakeLists.txt`)

**SAIR** (*Semantic Analysis for Intermediate Representation*) is the IR-level static memory-analysis consumer built on top of **Safetifier**'s reusable memory model (`MemoryState`, `MemoryStateMerger`), CFG/dataflow engine (`safetifier/cfg/`), and **IR Middleend**'s `IRFunction` / `IRInstruction` structures.

## 2. Conceptual Role vs. Verified Implementation

| Aspect | Conceptual role | Verified repository status |
|---|---|---|
| Distinction from frontend semantic analysis | Validates IR semantics/memory safety, separate from AST `semantic::analyzer` | Verified: operates strictly on `IRFunction` / `IRInstruction`, zero dependency on AST |
| Reuse of Safetifier library | Consumes `MemoryState` and `MemoryStateMerger` instead of duplicating memory model | Verified: `#include "safetifier/state/memory_state.h"` and `memory_state_merging.h` |
| CFG construction & graph queries | Builds CFG from `IRFunction`, computes predecessors/successors/reachability/RPO | Implemented in `safetifier/cfg/` (`cfgBuild`, `dataflowAnalysis`), **blocked by duplicate `worklist` defs in `cfg.hxx`** |
| Dataflow fixed-point propagation | Propagates `MemoryState` across CFG blocks via transfer functions | Implemented (`DataFlowSolver`, `transfer*`), **limited opcodes (`LOAD`/`CALL`/`STORE` simplified)** |
| Use-After-Free / Double-Free analysis | Detects UAF and double-free on IR operations | Partial (`analyzeUAF` in `sair/analyses/uaf/`), **`analyzeCall` fixed to `uaf_results`; brace/UB bugs remain in `analyzeInstruction` `STORE`/`CALL`** |
| Memory leak detection pass | Reports allocations left `LIVE` at exit blocks | **Not implemented** (only mentioned in comments/docs) |
| Unified SAIR pass runner / driver | Runs CFG → Solver → UAF → diagnostics over an `IRModule` | **Not implemented** |

## 3. Documents in This Section

| Document | Primary source files |
|---|---|
| [CFG Engine and Builder](cfg-engine-and-builder.md) | `safetifier/cfg/engine/{cfg.hxx, edge.hxx}`, `safetifier/cfg/analysis/{cfg.h, cfg.cxx}` |
| [Dataflow Analysis and Solver](dataflow-and-solver.md) | `safetifier/cfg/analysis/dataflow/{dataflow.cxx, dataflowstate.cxx, transfer_functions.cxx, solver/solver.{hxx,cxx}}` |
| [UAF Analysis](uaf-analysis.md) | `safetifier/sair/analyses/uaf/{uaf_state.h, uaf_methods.h, uaf.cxx}` |

## 4. Verified Gaps in CFG & SAIR

1. **Duplicate inline definitions:** `safetifier/cfg/engine/cfg.hxx` defines `cfg::worklist::push` and `cfg::worklist::empty` **twice** identically!
2. **Stale umbrella header:** `include/sair.hxx` still references `safetifier/sair/cfg/...` instead of `safetifier/cfg/...` (use `include/cfg.hxx` and `include/uaf_analysis.hxx`).
3. **Missing explicit standard headers:** `cfg.hxx`, `cfg.cxx`, and `uaf_methods.h` omit `<vector>` / `<limits>`.
4. **No link/include declarations** in `compiler/tkc_static_analysis/safetifier/CMakeLists.txt`.

---

**Related:** [Safetifier Index](../index.md) · [Memory State](../memory-state.md) · [IR Data Model](../../intermediate-representation/ir-data-model.md) · [Verified Issues](../../development/verified-issues.md)
