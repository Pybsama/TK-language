# SAIR — Use-After-Free (UAF) Analysis

**Language:** English | [Українська](../../../uk/safetifier/sair/uaf-analysis.md)

---

## 1. Introduction

**Location:** `compiler/tkc_static_analysis/safetifier/sair/analyses/uaf/`  
**CMake target:** `tkc_safetifier` (`compiler/tkc_static_analysis/safetifier/CMakeLists.txt`)  
**Umbrella headers:** `include/uaf_analysis.hxx`, `include/sair.hxx`

| File | Responsibility |
|---|---|
| `uaf_state.h` | `UAFResult`, `uaf_results`, `FreeInfo`, `UAFDiagnostic` |
| `uaf_methods.h` | `class analyzeUAF` declaration and private `messtype` enum |
| `uaf.cxx` | Implementations of `getAllocationState`, `checkDereference`, `checkPointerUse`, `resolvePointer`, `analyzePointer`, `analyzeInstruction`, `analyzeReturn`, `analyzeFree`, `analyzeCall` |

`analyzeUAF` is the sole safety-check consumer implemented under `sair/analyses/`. It classifies individual IR operations (`LOAD`, `STORE`, `CALL`, `RET`, `FREE`) and pointer queries using Safetifier's `MemoryState`.

## 2. Purpose and Responsibilities

- Classify pointer-based operations into `UAFResult` states (`SAFE`, `USE_AFTER_FREE`, `DOUBLE_FREE`, `POSSIBLE_UAF`, `UNKNOWN`) and aggregate call checks into `uaf_results` (`HAVE_UAFS`, `HAVE_UNKOWNS`, `HAVE_UAFS_AND_UNKOWNS`, `ALL_SAFES`).
- Reuse `MemoryState`, `PointerInfo`, and `AllocationInfo` from `safetifier/state/` without maintaining a parallel memory model.
- Provide two API styles:
  1. **Stateful queries** reading `this->memory` (`getAllocationState`, `checkDereference`, `checkPointerUse`, `resolvePointer`).
  2. **Stateless IR checks** accepting an explicit `const MemoryState& state` parameter (`analyzeInstruction`, `analyzeFree`, `analyzeCall`, `analyzeReturn`, and private `analyzePointer`).

## 3. Architecture

- `analyzeUAF::memory` is a **non-owning mutable reference** (`explicit analyzeUAF(MemoryState& memory)`). The referenced `MemoryState` must outlive the `analyzeUAF` instance.
- `analyzeUAF` does **not** detect memory leaks, traverse a CFG, run `DataFlowSolver`, or emit `UAFDiagnostic`/`FreeInfo` records.

## 4. Internal Implementation

### 4.1 Stateful Query Methods (`uaf.cxx`)

- **`getAllocationState(id)`:** Declared as `getAllocationState(AllocationId id) const` in `uaf_methods.h` but defined as `getAllocationState(VariableId id) const` in `uaf.cxx`. It looks up a **pointer** via `memory.getPointer(id)` and inspects all target allocations (explicitly returning `UNKNOWN` for `AllocationState::UNKNOWN`/`ESCAPED`).
- **`checkDereference(VariableId id)`:** Returns `true` iff pointer exists, `targets` is non-empty, `!mayBeNull`, `getPointerState(id) == VALID`, and `getAllocationState(id) == LIVE`.
- **`checkPointerUse(VariableId id)`:** Returns `true` for `NULLPTR` or when `targets` is non-empty, `getPointerState(id) == VALID`, and `getAllocationState(id) == LIVE`.
- **`resolvePointer(VariableId id) const`:** Returns the sole `AllocationId` when `targets.size() == 1`, else `std::nullopt`.

### 4.2 Stateless IR Checks (`uaf.cxx`)

- **`analyzePointer(VariableId id, const MemoryState& state)`:** Inspects `pointer->state` and target allocation states. Returns `SAFE` for `NULLPTR`, `USE_AFTER_FREE` for `DANGLING` or strictly `{FREED}` (non-nullable), `POSSIBLE_UAF` for mixed/`MAYBE_FREED`/`{FREED, mayBeNull}`, `UNKNOWN` otherwise.
- **`analyzeInstruction(const IRInstruction&, const MemoryState&)`:**
  - `LOAD`: calls `analyzePointer(operands[0].id, state)`.
  - **`STORE` (verified critical bug):** Misplaced closing brace `}` puts `pointerId` and `return analyzePointer(...)` *inside* the invalid-input `if` branch. Every valid `STORE` skips the `if`, exits the `switch`, and falls off the end of the function (**Undefined Behavior**).
  - **`CALL` (verified critical bug):** Misplaced closing brace `}` puts `return UAFResult::UNKNOWN;` inside `if (operand.type != IRType::PTR) { continue; ... }`, so `CALL` always returns `UAFResult::SAFE`.
  - `default:`: returns `UAFResult::SAFE` (`FREE` and `RET` are not routed here).
- **`analyzeReturn(const IRInstruction&, const MemoryState&)`:** Returns `UNKNOWN` for non-`RET`, empty operands (void return), or `>1` operands; `SAFE` for non-`PTR`; delegates `PTR` to `state.getPointerState(operand.id)`.
- **`analyzeFree(VariableId id, const MemoryState& state)`:** Returns `UNKNOWN` for null pointer entry, empty targets, or non-heap allocation; `SAFE` for `NULLPTR` or purely `LIVE`; `DOUBLE_FREE` for purely `FREED`; `UNKNOWN` for `MAYBE_FREED` or mixed sets.
- **`analyzeCall(const IRInstruction&, const MemoryState&)`:** Now returns `uaf_results` (switch fallthrough fixed with `continue;` in every branch!). Note that empty operand lists (`operands.size() == 0`) return `uaf_results::HAVE_UNKOWNS` (note spelling `UNKOWNS`).

## 5. Public API and Interfaces

### 5.1 `uaf_state.h`

| Symbol | Kind | Enumerators / Fields |
|---|---|---|
| `UAFResult` | `enum class` | `SAFE`, `USE_AFTER_FREE`, `DOUBLE_FREE`, `POSSIBLE_UAF`, `UNKNOWN` |
| `uaf_results` | `enum class` | `HAVE_UAFS`, `HAVE_UNKOWNS`, `HAVE_UAFS_AND_UNKOWNS`, `ALL_SAFES` |
| `FreeInfo` | `struct` | `cfg::blockId block;` *(unused)* |
| `UAFDiagnostic` | `struct` | `UAFResult result; VariableId pointer; AllocationId allocation; cfg::blockId block;` *(unused)* |

### 5.2 `class analyzeUAF` (`uaf_methods.h`)

| Method | Signature | State source |
|---|---|---|
| Constructor | `explicit analyzeUAF(MemoryState& memory)` | Stores `MemoryState&` |
| `getAllocationState` | `AllocationState getAllocationState(AllocationId id) const` *(body uses `VariableId`)* | `this->memory` |
| `checkDereference` | `bool checkDereference(VariableId id)` | `this->memory` |
| `checkPointerUse` | `bool checkPointerUse(VariableId id)` | `this->memory` |
| `resolvePointer` | `std::optional<AllocationId> resolvePointer(VariableId id) const` | `this->memory` |
| `analyzeInstruction` | `UAFResult analyzeInstruction(const IRInstruction&, const MemoryState&) const` | `state` arg |
| `analyzeFree` | `UAFResult analyzeFree(VariableId id, const MemoryState&) const` | `state` arg |
| `analyzeCall` | `uaf_results analyzeCall(const IRInstruction&, const MemoryState&) const` | `state` arg |
| `analyzeReturn` | `UAFResult analyzeReturn(const IRInstruction&, const MemoryState&) const` | `state` arg |

## 6. Examples and Usage Scenarios

```cpp
MemoryState ms;
AllocationId a = ms.createAllocation();
ms.bindPointer(10, a);
ms.freeAllocation(a);

analyzeUAF uaf(ms);
bool ok = uaf.checkDereference(10); // false
UAFResult rf = uaf.analyzeFree(10, ms); // UAFResult::DOUBLE_FREE
```

## 7. Limitations and Verified Defects

1. **`STORE` unreachable code + UB** in `analyzeInstruction()` (misplaced `}`).
2. **`CALL` always returns `SAFE`** in `analyzeInstruction()` (misplaced `}`).
3. **`analyzeCall()` returns `HAVE_UNKOWNS`** for 0-argument calls (and note enum spelling `HAVE_UNKOWNS`).
4. **`analyzeInstruction()` ignores `FREE` and `RET`** (returns `SAFE` via `default:`).
5. **`analyzeReturn()` treats 0-operand `void` `RET` as `UNKNOWN`.**
6. **`analyzeFree()` never returns `POSSIBLE_UAF`** and has unused local `pointerState`.
7. **Misleading declaration** `getAllocationState(AllocationId id)` (body treats parameter as `VariableId`).
8. **Unused declarations:** `FreeInfo`, `UAFDiagnostic`, `analyzeUAF::messtype`.
9. **No leak analysis, no diagnostic emission, and zero unit tests.**

---

**Related:** [SAIR Index](index.md) · [Dataflow and Solver](dataflow-and-solver.md) · [Memory State](../memory-state.md) · [Memory State Merging](../memory-state-merging.md) · [Verified Issues](../../development/verified-issues.md)
