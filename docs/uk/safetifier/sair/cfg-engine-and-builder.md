# SAIR — Рушій і побудовник CFG

**Мова:** Українська | [English](../../../en/safetifier/sair/cfg-engine-and-builder.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/cfg/engine/{cfg.hxx, edge.hxx}` та `compiler/tkc_static_analysis/safetifier/cfg/analysis/{cfg.h, cfg.cxx}`  
**Ціль CMake:** `tkc_safetifier` (`compiler/tkc_static_analysis/safetifier/CMakeLists.txt`)  
**Збірний заголовок:** `include/cfg.hxx` *(примітка: `include/sair.hxx` усе ще використовує застарілі шляхи `safetifier/sair/cfg/...`)*

Підсистема CFG огортає `IRFunction` у явний орієнтований граф базових блоків і типізованих ребер (`NORMAL`, `TRUE_BRANCH`, `FALSE_BRANCH`), приєднуючи до кожного блоку необов’язкові слоти `in`/`out` `MemoryState` для потокового аналізу даних.

## 2. Призначення та відповідальності

- Визначати типи графа CFG, види ребер, стан аналізу на рівні блоку та FIFO-структуру `cfg::worklist` із дедуплікацією.
- Будувати вершини й ребра CFG безпосередньо з термінуючих інструкцій IR (`JMP`, `BR`, `RET`).
- Забезпечувати передумови цілісності графа за допомогою винятків.

## 3. Архітектура

```mermaid
classDiagram
    class control_flow_graph {
        +const IRFunction* function
        +blockId entry
        +vector~basic_block~ blocks
        +vector~edge~ edges
        +analysis_state analysis
    }
    class basic_block {
        +blockId id
        +vector~edgeId~ predecessors
        +vector~edgeId~ successors
    }
    class edge {
        +edgeId id
        +blockId from
        +blockId to
        +edge_type type
    }
    class analysis_state {
        +unordered_map~blockId, block_memory_state~ blocks
    }
    class block_memory_state {
        +optional~MemoryState~ in
        +optional~MemoryState~ out
    }
    control_flow_graph *-- basic_block
    control_flow_graph *-- edge
    control_flow_graph *-- analysis_state
    analysis_state *-- block_memory_state
```

## 4. Внутрішня реалізація

### 4.1 Базові типи (`namespace cfg`)

- `blockId = uint32_t`, `edgeId = uint32_t`.
- `enum class edge_type { NORMAL, TRUE_BRANCH, FALSE_BRANCH }`.
- `struct worklist`: `std::queue<blockId> queue` + `std::unordered_set<blockId> inQueue`.
  - `push(id)`: додає в чергу, лише якщо `inQueue.insert(id).second` повертає `true` ($O(1)$ у середньому).
  - `pop()`: викидає `std::runtime_error("Worklist is empty")`, якщо порожня; виймає перший елемент і видаляє його з `inQueue`.
  - `empty() const`: повертає `queue.empty()`.
  - **Перевірений дефект компіляції:** `cfg/engine/cfg.hxx` визначає `push` та `empty` **двічі** ідентично (рядки 64–81), що спричиняє помилку повторного визначення.

### 4.2 `cfgBuild::build(const IRFunction* function)` (`cfg/analysis/cfg.cxx`)

1. Відхиляє `function == nullptr` (`std::invalid_argument`).
2. Відхиляє `function->blocks.empty()` (`std::logic_error`).
3. Відхиляє `function->blocks.size() > UINT32_MAX` (`std::overflow_error`).
4. Встановлює `graph.function = function`, `graph.entry = 0`.
5. Створює `function->blocks.size()` записів `cfg::basic_block` із послідовними ID `0..n-1`.
6. Викликає `buildEdges(graph)` і повертає `graph`.

### 4.3 `cfgBuild::buildEdges(graph)` та `addEdge(graph, from, to, type)`

1. Очищує `graph.edges` та `predecessors`/`successors` кожного блоку.
2. Для кожного IR-блоку `i`:
   - Перевіряє `graph.blocks[i].id == i` і `!irBlock.instructions.empty()`.
   - Аналізує `terminator = irBlock.instructions.back()`:
     - `IRcode::JMP`: вимагає `targets.size() == 1`; додає ребро `NORMAL` до `targets[0]`.
     - `IRcode::BR`: вимагає `targets.size() == 2`; додає ребро `TRUE_BRANCH` до `targets[0]` та `FALSE_BRANCH` до `targets[1]`.
     - `IRcode::RET`: не додає вихідних ребер.
     - Інше: викидає `std::logic_error("CFG: BasicBlock has no valid terminator")`.
3. `addEdge`: перевіряє межі (`from`, `to < blocks.size()`), дедуплікує лінійним скануванням `(from, to, type)`, перевіряє переповнення `edgeId`, додає ребро та записує `edgeId` у `successors` і `predecessors`.

**Складність:** Побудова ребер у найгіршому випадку — $O(B + E^2)$ через лінійну перевірку дублікатів в `addEdge` (типово $E \le 2B$).

## 5. Публічний API та інтерфейси

| Символ | Заголовок | Роль |
|---|---|---|
| `cfg::blockId`, `cfg::edgeId`, `cfg::edge_type`, `cfg::edge` | `edge.hxx` | Псевдоніми ID і запис ребра |
| `cfg::block_memory_state`, `cfg::analysis_state`, `cfg::basic_block`, `cfg::control_flow_graph`, `cfg::worklist` | `cfg.hxx` | Структури даних графа та розв’язувача |
| `cfgBuild::addEdge`, `cfgBuild::buildEdges`, `cfgBuild::build` | `cfg.h` | Побудова CFG |

## 6. Приклади та сценарії використання

```cpp
cfgBuild builder;
cfg::control_flow_graph graph = builder.build(irFunction);
// irFunction повинна пережити graph і не переміщуватися / реаллокуватися
```

## 7. Обмеження

- **Дубльовані `inline`-визначення** `cfg::worklist::push` та `cfg::worklist::empty` у `cfg/engine/cfg.hxx`.
- **Застарілий збірний заголовок:** `include/sair.hxx` досі посилається на `safetifier/sair/cfg/...` замість `safetifier/cfg/...` (використовуйте `include/cfg.hxx`).
- **Відсутні `#include <vector>` і `<limits>`:** `cfg.hxx` використовує `std::vector`, а `cfg.cxx` — `std::numeric_limits` без явних підключень.
- **Неволодіючий `IRFunction*`:** Викликач має зберігати `IRFunction` та її `blocks` стабільними.
- **Немає відсікання недосяжних блоків:** Недосяжні блоки IR залишаються в `graph.blocks` (хоча `DataFlowSolver` ініціалізує лише досяжні з `entry`).

---

**Пов’язані матеріали:** [Індекс SAIR](index.md) · [Dataflow і розв’язувач](dataflow-and-solver.md) · [Модель даних IR](../../intermediate-representation/ir-data-model.md) · [Перевірені проблеми](../../development/verified-issues.md)
