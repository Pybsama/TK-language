# SAIR — Аналіз Use-After-Free (UAF)

**Мова:** Українська | [English](../../../en/safetifier/sair/uaf-analysis.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_static_analysis/safetifier/sair/analyses/uaf/`  
**Ціль CMake:** `tkc_safetifier` (`compiler/tkc_static_analysis/safetifier/CMakeLists.txt`)  
**Збірні заголовки:** `include/uaf_analysis.hxx`, `include/sair.hxx`

| Файл | Відповідальність |
|---|---|
| `uaf_state.h` | `UAFResult`, `uaf_results`, `FreeInfo`, `UAFDiagnostic` |
| `uaf_methods.h` | Оголошення `class analyzeUAF` та приватний enum `messtype` |
| `uaf.cxx` | Реалізації `getAllocationState`, `checkDereference`, `checkPointerUse`, `resolvePointer`, `analyzePointer`, `analyzeInstruction`, `analyzeReturn`, `analyzeFree`, `analyzeCall` |

`analyzeUAF` — це єдиний реалізований споживач перевірок безпеки у `sair/analyses/`. Він класифікує окремі операції IR (`LOAD`, `STORE`, `CALL`, `RET`, `FREE`) і запити щодо вказівників за допомогою `MemoryState` із Safetifier.

## 2. Призначення та відповідальності

- Класифікувати операції над вказівниками у стани `UAFResult` (`SAFE`, `USE_AFTER_FREE`, `DOUBLE_FREE`, `POSSIBLE_UAF`, `UNKNOWN`) та агрегувати перевірки викликів у `uaf_results` (`HAVE_UAFS`, `HAVE_UNKOWNS`, `HAVE_UAFS_AND_UNKOWNS`, `ALL_SAFES`).
- Повторно використовувати `MemoryState`, `PointerInfo` та `AllocationInfo` із `safetifier/state/` без дублювання моделі пам’яті.
- Надавати два стилі API:
  1. **Запити зі станом**, що читають `this->memory` (`getAllocationState`, `checkDereference`, `checkPointerUse`, `resolvePointer`).
  2. **Перевірки IR без стану**, що приймають явний параметр `const MemoryState& state` (`analyzeInstruction`, `analyzeFree`, `analyzeCall`, `analyzeReturn` і приватний `analyzePointer`).

## 3. Архітектура

- `analyzeUAF::memory` — це **неволодіюче змінне посилання** (`explicit analyzeUAF(MemoryState& memory)`). Об’єкт `MemoryState` має пережити екземпляр `analyzeUAF`.
- `analyzeUAF` **не** виявляє витоки пам’яті, не обходить CFG, не запускає `DataFlowSolver` і не формує записи `UAFDiagnostic`/`FreeInfo`.

## 4. Внутрішня реалізація

### 4.1 Методи запиту зі станом (`uaf.cxx`)

- **`getAllocationState(id)`:** Оголошено як `getAllocationState(AllocationId id) const` у `uaf_methods.h`, але визначено як `getAllocationState(VariableId id) const` у `uaf.cxx`. Шукає **вказівник** через `memory.getPointer(id)` і перевіряє всі цільові алокації (явно повертаючи `UNKNOWN` для `AllocationState::UNKNOWN`/`ESCAPED`).
- **`checkDereference(VariableId id)`:** Повертає `true`, лише якщо вказівник існує, `targets` непорожній, `!mayBeNull`, `getPointerState(id) == VALID` і `getAllocationState(id) == LIVE`.
- **`checkPointerUse(VariableId id)`:** Повертає `true` для `NULLPTR` або коли `targets` непорожній, `getPointerState(id) == VALID` і `getAllocationState(id) == LIVE`.
- **`resolvePointer(VariableId id) const`:** Повертає єдиний `AllocationId`, коли `targets.size() == 1`, інакше `std::nullopt`.

### 4.2 Перевірки IR без стану (`uaf.cxx`)

- **`analyzePointer(VariableId id, const MemoryState& state)`:** Перевіряє `pointer->state` і стани цільових алокацій. Повертає `SAFE` для `NULLPTR`, `USE_AFTER_FREE` для `DANGLING` або суто `{FREED}` (не-nullable), `POSSIBLE_UAF` для змішаних/`MAYBE_FREED`/`{FREED, mayBeNull}`, `UNKNOWN` в інших випадках.
- **`analyzeInstruction(const IRInstruction&, const MemoryState&)`:**
  - `LOAD`: викликає `analyzePointer(operands[0].id, state)`.
  - **`STORE` (перевірений критичний дефект):** Неправильно розміщена закриваюча дужка `}` залишає `pointerId` і `return analyzePointer(...)` *всередині* гілки `if` для некоректних входів. Кожен валідний `STORE` пропускає `if`, виходить із `switch` і завершує функцію без `return` (**Undefined Behavior**).
  - **`CALL` (перевірений критичний дефект):** Неправильно розміщена закриваюча дужка `}` залишає `return UAFResult::UNKNOWN;` усередині `if (operand.type != IRType::PTR) { continue; ... }`, тому `CALL` завжди повертає `UAFResult::SAFE`.
  - `default:`: повертає `UAFResult::SAFE` (`FREE` і `RET` сюди не маршрутизуються).
- **`analyzeReturn(const IRInstruction&, const MemoryState&)`:** Повертає `UNKNOWN` для не-`RET`, порожнього списку операндів (void return) або `>1` операндів; `SAFE` для не-`PTR`; для `PTR` делегує до `state.getPointerState(operand.id)`.
- **`analyzeFree(VariableId id, const MemoryState& state)`:** Повертає `UNKNOWN` для відсутнього вказівника, порожніх `targets` або не-heap алокації; `SAFE` для `NULLPTR` або суто `LIVE`; `DOUBLE_FREE` для суто `FREED`; `UNKNOWN` для `MAYBE_FREED` чи змішаних множин.
- **`analyzeCall(const IRInstruction&, const MemoryState&)`:** Тепер повертає `uaf_results` (fallthrough у `switch` виправлено за допомогою `continue;` у кожній гілці!). Зауважте, що виклики з нульовою кількістю аргументів (`operands.size() == 0`) повертають `uaf_results::HAVE_UNKOWNS` (зверніть увагу на написання `UNKOWNS`).

## 5. Публічний API та інтерфейси

### 5.1 `uaf_state.h`

| Символ | Вид | Значення / Поля |
|---|---|---|
| `UAFResult` | `enum class` | `SAFE`, `USE_AFTER_FREE`, `DOUBLE_FREE`, `POSSIBLE_UAF`, `UNKNOWN` |
| `uaf_results` | `enum class` | `HAVE_UAFS`, `HAVE_UNKOWNS`, `HAVE_UAFS_AND_UNKOWNS`, `ALL_SAFES` |
| `FreeInfo` | `struct` | `cfg::blockId block;` *(не використовується)* |
| `UAFDiagnostic` | `struct` | `UAFResult result; VariableId pointer; AllocationId allocation; cfg::blockId block;` *(не використовується)* |

### 5.2 `class analyzeUAF` (`uaf_methods.h`)

| Метод | Сигнатура | Джерело стану |
|---|---|---|
| Конструктор | `explicit analyzeUAF(MemoryState& memory)` | Зберігає `MemoryState&` |
| `getAllocationState` | `AllocationState getAllocationState(AllocationId id) const` *(тіло використовує `VariableId`)* | `this->memory` |
| `checkDereference` | `bool checkDereference(VariableId id)` | `this->memory` |
| `checkPointerUse` | `bool checkPointerUse(VariableId id)` | `this->memory` |
| `resolvePointer` | `std::optional<AllocationId> resolvePointer(VariableId id) const` | `this->memory` |
| `analyzeInstruction` | `UAFResult analyzeInstruction(const IRInstruction&, const MemoryState&) const` | аргумент `state` |
| `analyzeFree` | `UAFResult analyzeFree(VariableId id, const MemoryState&) const` | аргумент `state` |
| `analyzeCall` | `uaf_results analyzeCall(const IRInstruction&, const MemoryState&) const` | аргумент `state` |
| `analyzeReturn` | `UAFResult analyzeReturn(const IRInstruction&, const MemoryState&) const` | аргумент `state` |

## 6. Приклади та сценарії використання

```cpp
MemoryState ms;
AllocationId a = ms.createAllocation();
ms.bindPointer(10, a);
ms.freeAllocation(a);

analyzeUAF uaf(ms);
bool ok = uaf.checkDereference(10); // false
UAFResult rf = uaf.analyzeFree(10, ms); // UAFResult::DOUBLE_FREE
```

## 7. Обмеження та перевірені дефекти

1. **Недосяжний код і UB для `STORE`** в `analyzeInstruction()` (зміщена `}`).
2. **`CALL` завжди повертає `SAFE`** в `analyzeInstruction()` (зміщена `}`).
3. **`analyzeCall()` повертає `HAVE_UNKOWNS`** для викликів із 0 аргументами (і написання `HAVE_UNKOWNS`).
4. **`analyzeInstruction()` ігнорує `FREE` і `RET`** (повертає `SAFE` через `default:`).
5. **`analyzeReturn()` вважає `void` `RET` без операндів за `UNKNOWN`.**
6. **`analyzeFree()` ніколи не повертає `POSSIBLE_UAF`** і містить невикористану локальну змінну `pointerState`.
7. **Оманливе оголошення** `getAllocationState(AllocationId id)` (тіло трактує параметр як `VariableId`).
8. **Невикористані оголошення:** `FreeInfo`, `UAFDiagnostic`, `analyzeUAF::messtype`.
9. **Немає аналізатора витоків, видачі діагностики та модульних тестів.**

---

**Пов’язані матеріали:** [Індекс SAIR](index.md) · [Dataflow і розв’язувач](dataflow-and-solver.md) · [Стан пам’яті](../memory-state.md) · [Злиття станів](../memory-state-merging.md) · [Перевірені проблеми](../../development/verified-issues.md)
