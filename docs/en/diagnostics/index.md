# Diagnostics (`compiler/tkc_diagnostics/`)

**Language:** English | [Українська](../../uk/diagnostics/index.md)

---

## 1. Purpose

`tkc_diagnostics` provides diagnostic taxonomy definitions (`subsystem`, `level`), a `diagnostic_info` record embedding `gor::object`, a random 6-character diagnostic code generator (`diagnostic_code_gen`), and console formatting via `diagnostics::throw_diagnostic` (`src/throw_diagnostic.cxx`).

It is **not** currently called by any other compiler subsystem.

## 2. Documents in This Section

| Document | Primary source files |
|---|---|
| [Diagnostics Engine](diagnostics-engine.md) | `diagnostic_types.hxx`, `diagnostics_definitions.hxx`, `src/diagnostic_code_generator.cxx`, `src/throw_diagnostic.cxx` |

**CMake target:** `tkc_diagnostic` *(note singular name vs directory `tkc_diagnostics`)*  
**Umbrella header:** `include/diagnostic.hxx`

---

**Related:** [Documentation Index](../index.md) · [Global Object Register](../global-object-register/index.md) · [Common and Source Location](../frontend/common-and-source-location.md) · [Build System](../development/build-system.md)
