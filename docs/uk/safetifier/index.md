# Safetifier (`compiler/tkc_static_analysis/safetifier/`)

**Мова:** Українська | [English](../../en/safetifier/index.md)

---

## 1. Призначення

**Safetifier** — це повторно використовувана бібліотека статичного аналізу безпеки пам’яті мови TK. Вона містить:

- Абстрактну модель алокацій і вказівників (`state/`).
- Об’єднання станів на точках злиття потоку керування (`MemoryStateMerger`).
- Ранню заготовку моделі запозичень лише у вигляді заголовка (`borrow/`).
- Рушій CFG і потокового аналізу даних (`cfg/`), перенесений із `sair/` у `safetifier/cfg/`.
- **SAIR** (`sair/analyses/uaf/`) — перевірки рівня IR на Use-After-Free та Double-Free, що повторно використовують `MemoryState`.

> **Архітектурне розмежування:** **Safetifier** надає повторно використовувану модель безпеки пам’яті, злиття станів, заготовку borrow і рушій CFG/dataflow (`state/`, `borrow/`, `cfg/`). **SAIR** (*Semantic Analysis for Intermediate Representation*) розташовано у `safetifier/sair/` і він реалізує перевірки, специфічні для IR (наразі `uaf/`).

## 2. Документи цього розділу

| Документ | Зміст | Ціль CMake |
|---|---|---|
| [Модель стану пам’яті](memory-state.md) | `AllocationId`, `VariableId`, `FreeResult`, `AllocationState`, `PointerState`, `AllocationInfo`, `PointerInfo`, `MemoryState` | `tkc_sftr_state` |
| [Злиття станів пам’яті](memory-state-merging.md) | Правила решітки `MemoryStateMerger` та перевантаження з `std::optional` | `tkc_sftr_state` |
| [Модель запозичень (заготовка)](borrow-model.md) | `borrow/MemoryModel/state.h` (`BorrowKind`, `BorrowInfo`, `borrowState`, `state`) | Не в CMake |
| [SAIR — Огляд](sair/index.md) | Роль SAIR, фактичні межі реалізації, збірні заголовки (`include/sair.hxx`, `include/cfg.hxx`, `include/ms.hxx`, `include/uaf_analysis.hxx`) | `tkc_safetifier` |
| [SAIR — Рушій і побудовник CFG](sair/cfg-engine-and-builder.md) | `cfg::*`, `edge`, `worklist`, `cfgBuild` (`safetifier/cfg/`) | `tkc_safetifier` |
| [SAIR — Dataflow і розв’язувач](sair/dataflow-and-solver.md) | `dataflowAnalysis`, досяжність/RPO, transfer-функції, `DataFlowSolver` (`safetifier/cfg/analysis/dataflow/`) | `tkc_safetifier` |
| [SAIR — Аналіз UAF](sair/uaf-analysis.md) | `UAFResult`, `uaf_results`, `FreeInfo`, `UAFDiagnostic`, `analyzeUAF` (`safetifier/sair/analyses/uaf/`) | `tkc_safetifier` |

## 3. Загальна архітектура

```mermaid
flowchart TD
    STATE["safetifier/state\n(MemoryState, MemoryStateMerger)"] --> SAIR_CFG["safetifier/cfg\n(CFG + Dataflow + DataFlowSolver)"]
    STATE --> SAIR_UAF["safetifier/sair/analyses/uaf\n(analyzeUAF)"]
    STATE --> BORROW["safetifier/borrow/MemoryModel/state.h\n(лише заготовка заголовка)"]
    IR["tkc_ir_middleend\n(IRFunction, IRInstruction)"] --> SAIR_CFG
    IR --> SAIR_UAF
```

**Примітки щодо збірних заголовків:**
- `include/cfg.hxx` вказує на актуальні шляхи `safetifier/cfg/...`.
- `include/uaf_analysis.hxx` вказує на `safetifier/sair/analyses/uaf/...`.
- `include/sair.hxx` усе ще містить **застарілі** шляхи `safetifier/sair/cfg/...`.
- `include/ms.hxx` підключає `memory_state_merging.h` **двічі** і пропускає `memory_state.h`.

---

**Пов’язані матеріали:** [Індекс документації](../index.md) · [Індекс IR](../intermediate-representation/index.md) · [Індекс SAIR](sair/index.md) · [Перевірені проблеми](../development/verified-issues.md)
