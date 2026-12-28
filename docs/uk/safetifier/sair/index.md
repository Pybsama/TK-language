# SAIR — Семантичний аналіз проміжного представлення

**Мова:** Українська | [English](../../../en/safetifier/sair/index.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/sair/` (аналізи) та `compiler/tkc_static_analysis/safetifier/cfg/` (рушій CFG і dataflow)  
**Збірні заголовки:** `include/cfg.hxx`, `include/uaf_analysis.hxx`, `include/sair.hxx` *(примітка: `sair.hxx` усе ще містить застарілі шляхи `safetifier/sair/cfg/...`)*  
**Ціль CMake:** `tkc_safetifier` (`compiler/tkc_static_analysis/safetifier/CMakeLists.txt`)

**SAIR** (*Semantic Analysis for Intermediate Representation*) — це споживач статичного аналізу пам’яті рівня IR, побудований поверх повторно використовуваної моделі пам’яті **Safetifier** (`MemoryState`, `MemoryStateMerger`), рушія CFG/dataflow (`safetifier/cfg/`) та структур `IRFunction` / `IRInstruction` з **IR Middleend**.

## 2. Концептуальна роль проти перевіреної реалізації

| Аспект | Концептуальна роль | Перевірений статус у репозиторії |
|---|---|---|
| Відокремлення від семантичного аналізу фронтенду | Перевіряє семантику/безпеку пам’яті IR окремо від AST `semantic::analyzer` | Підтверджено: працює суто з `IRFunction` / `IRInstruction`, без залежності від AST |
| Повторне використання бібліотеки Safetifier | Використовує `MemoryState` і `MemoryStateMerger` замість дублювання моделі пам’яті | Підтверджено: `#include "safetifier/state/memory_state.h"` і `memory_state_merging.h` |
| Побудова CFG та запити по графу | Будує CFG з `IRFunction`, обчислює попередників/наступників/досяжність/RPO | Реалізовано у `safetifier/cfg/` (`cfgBuild`, `dataflowAnalysis`), **заблоковано дубльованими `worklist` у `cfg.hxx`** |
| Поширення станів (dataflow fixed-point) | Поширює `MemoryState` по блоках CFG через transfer-функції | Реалізовано (`DataFlowSolver`, `transfer*`), **обмежений набір опкодів (`LOAD`/`CALL`/`STORE` спрощено)** |
| Аналіз Use-After-Free / Double-Free | Виявляє UAF і double-free на операціях IR | Частково (`analyzeUAF` у `sair/analyses/uaf/`), **`analyzeCall` виправлено на `uaf_results`; помилки дужок/UB лишаються в `analyzeInstruction` для `STORE`/`CALL`** |
| Прохід виявлення витоків пам’яті | Повідомляє про алокації, що залишилися `LIVE` на виході | **Не реалізовано** (згадано лише у коментарях/документації) |
| Єдиний драйвер SAIR | Запускає CFG → Solver → UAF → діагностику над `IRModule` | **Не реалізовано** |

## 3. Документи цього розділу

| Документ | Основні файли коду |
|---|---|
| [Рушій і побудовник CFG](cfg-engine-and-builder.md) | `safetifier/cfg/engine/{cfg.hxx, edge.hxx}`, `safetifier/cfg/analysis/{cfg.h, cfg.cxx}` |
| [Dataflow і розв’язувач](dataflow-and-solver.md) | `safetifier/cfg/analysis/dataflow/{dataflow.cxx, dataflowstate.cxx, transfer_functions.cxx, solver/solver.{hxx,cxx}}` |
| [Аналіз UAF](uaf-analysis.md) | `safetifier/sair/analyses/uaf/{uaf_state.h, uaf_methods.h, uaf.cxx}` |

## 4. Перевірені прогалини у CFG та SAIR

1. **Дубльовані inline-визначення:** `safetifier/cfg/engine/cfg.hxx` визначає `cfg::worklist::push` та `cfg::worklist::empty` **двічі** ідентично.
2. **Застарілий збірний заголовок:** `include/sair.hxx` досі посилається на `safetifier/sair/cfg/...` замість `safetifier/cfg/...` (використовуйте `include/cfg.hxx` і `include/uaf_analysis.hxx`).
3. **Відсутні явні стандартні заголовки:** `cfg.hxx`, `cfg.cxx` і `uaf_methods.h` не підключають `<vector>` / `<limits>`.
4. **Немає декларацій лінкування/шляхів включення** у `compiler/tkc_static_analysis/safetifier/CMakeLists.txt`.

---

**Пов’язані матеріали:** [Індекс Safetifier](../index.md) · [Стан пам’яті](../memory-state.md) · [Модель даних IR](../../intermediate-representation/ir-data-model.md) · [Перевірені проблеми](../../development/verified-issues.md)
