# Safetifier (`compiler/tkc_static_analysis/safetifier/`)

**Language:** English | [Українська](../../uk/safetifier/index.md)

---

## 1. Purpose

**Safetifier** is TK Language's reusable static memory-safety analysis library. It provides:

- An abstract allocation and pointer memory model (`state/`).
- Control-flow path joining (`MemoryStateMerger`).
- Early header-only borrow-state scaffolding (`borrow/`).
- A CFG & dataflow engine (`cfg/`), moved out of `sair/` into `safetifier/cfg/`.
- **SAIR** (`sair/analyses/uaf/`) — IR-level checks for Use-After-Free and Double-Free conditions reusing `MemoryState`.

> **Architectural distinction:** **Safetifier** provides the reusable memory-safety model, merging, borrow scaffolding, and CFG/dataflow engine (`state/`, `borrow/`, `cfg/`). **SAIR** (*Semantic Analysis for Intermediate Representation*) sits under `safetifier/sair/` and implements IR-specific analyses (currently `uaf/`).

## 2. Documents in This Section

| Document | Scope | CMake target |
|---|---|---|
| [Memory State](memory-state.md) | `AllocationId`, `VariableId`, `FreeResult`, `AllocationState`, `PointerState`, `AllocationInfo`, `PointerInfo`, `MemoryState` | `tkc_sftr_state` |
| [Memory State Merging](memory-state-merging.md) | `MemoryStateMerger` lattice rules and `std::optional` overloads | `tkc_sftr_state` |
| [Borrow Model (Scaffolding)](borrow-model.md) | `borrow/MemoryModel/state.h` (`BorrowKind`, `BorrowInfo`, `borrowState`, `state`) | Not in CMake |
| [SAIR — Overview](sair/index.md) | SAIR role, actual implementation boundary, umbrella headers (`include/sair.hxx`, `include/cfg.hxx`, `include/ms.hxx`, `include/uaf_analysis.hxx`) | `tkc_safetifier` |
| [SAIR — CFG Engine and Builder](sair/cfg-engine-and-builder.md) | `cfg::*`, `edge`, `worklist`, `cfgBuild` (`safetifier/cfg/`) | `tkc_safetifier` |
| [SAIR — Dataflow and Solver](sair/dataflow-and-solver.md) | `dataflowAnalysis`, reachability/RPO, transfer functions, `DataFlowSolver` (`safetifier/cfg/analysis/dataflow/`) | `tkc_safetifier` |
| [SAIR — UAF Analysis](sair/uaf-analysis.md) | `UAFResult`, `uaf_results`, `FreeInfo`, `UAFDiagnostic`, `analyzeUAF` (`safetifier/sair/analyses/uaf/`) | `tkc_safetifier` |

## 3. High-Level Architecture

```mermaid
flowchart TD
    STATE["safetifier/state\n(MemoryState, MemoryStateMerger)"] --> SAIR_CFG["safetifier/cfg\n(CFG + Dataflow + DataFlowSolver)"]
    STATE --> SAIR_UAF["safetifier/sair/analyses/uaf\n(analyzeUAF)"]
    STATE --> BORROW["safetifier/borrow/MemoryModel/state.h\n(header scaffolding only)"]
    IR["tkc_ir_middleend\n(IRFunction, IRInstruction)"] --> SAIR_CFG
    IR --> SAIR_UAF
```

**Umbrella header notes:**
- `include/cfg.hxx` points to the current `safetifier/cfg/...` paths.
- `include/uaf_analysis.hxx` points to `safetifier/sair/analyses/uaf/...`.
- `include/sair.hxx` still uses **stale** `safetifier/sair/cfg/...` paths.
- `include/ms.hxx` includes `memory_state_merging.h` **twice** and omits `memory_state.h`.

---

**Related:** [Documentation Index](../index.md) · [IR Index](../intermediate-representation/index.md) · [SAIR Index](sair/index.md) · [Verified Issues](../development/verified-issues.md)
