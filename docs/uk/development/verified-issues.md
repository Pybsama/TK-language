# Зведений каталог перевірених проблем

**Мова:** Українська | [English](../../en/development/verified-issues.md)

---

## 1. Вступ

Цей каталог об’єднує **кожний дефект, перевірений прямим оглядом вихідного коду** під час аудиту документації. Згідно з правилами проєкту, **жодні файли вихідного коду не змінювалися** для виправлення цих проблем.

## 2. Блокери збирання, лінкування та компіляції

| ID | Розташування | Проблема |
|---|---|---|
| B-01 | `CMakeLists.txt` | Викликає `add_subdirectory(compiler/tkc_frontend)` двічі; викликає `target_include_directories(tkc INTERFACE ...)` без визначення цілі `tkc` |
| B-02 | `tkc_ir_middleend`, `semantic`, `safetifier/state` `CMakeLists.txt` | Досі лінкують видалену ціль `tkc_includes` |
| B-03 | `compiler/tkc_frontend/CMakeLists.txt` | Застарілі шляхи вихідних файлів (`source/source_loader.cxx`, `file/file.cxx`), застарілі шляхи тестів (`common/source/tests/...`, `tests/fixtures/...`), і `parser_test` лінкує видалену `tkc_parser` |
| B-04 | `cmake/compiler_options.cmake` | Параметр `tkc`, але тіло використовує невизначений `${TARGET_NAME}` і жорстко фіксує `tkc`; функція ніде не викликається |
| B-05 | `compiler/tkc_frontend/lexer/lexer.hxx` | Дубльоване оголошення поля `std::string src;` всередині `class lexer` |
| B-06 | `source_loader.cxx`, `lexer/tests/test_lexer.cxx` | Викликають `lexer::mainlexer(source)` з 1 аргументом; заголовок вимагає `(const std::string&, std::string)` |
| B-07 | `tkc_global_object_register/src/global_symbol_table.cxx` | Використовує старі імена `gst::ObjectID` і `global_symbol_table_methods::` замість `gor::ObjectID` і `GOR::` |
| B-08 | `tkc_global_object_register/global_object_register.hxx` | Не-`inline` глобальне визначення `gor_make global_object_register;` спричиняє помилки ODR при лінкуванні |
| B-09 | `safetifier/cfg/engine/cfg.hxx` | Дубльовані ідентичні `inline`-визначення `cfg::worklist::push` і `cfg::worklist::empty` |
| B-10 | `include/sair.hxx`, `include/ms.hxx`, `include/parser.hxx`, `include/source.hxx` | `sair.hxx` містить застарілі `safetifier/sair/cfg/...`; `ms.hxx` двічі підключає `memory_state_merging.h` і пропускає `memory_state.h`; `parser.hxx` і `source.hxx` не мають префікса `compiler/` |
| B-11 | `semantic/symbol/symbol.hxx`, `semantic/analyzer/analyzer.hxx` | Чутливі до регістру розбіжності `#include` (`../Type/type.hxx`, `Type/type.hxx`) |
| B-12 | `safetifier/cfg/engine/cfg.hxx`, `cfg.cxx`, `uaf_methods.h` | Відсутні явні стандартні заголовки (`<vector>`, `<limits>`) |

## 3. Дефекти логіки та коректності

| ID | Розташування | Проблема |
|---|---|---|
| L-01 | `compiler/tkc_frontend/lexer/src/lexer.cxx` | Перевернуте присвоєння `source_name = filename;`; `tokenLocation = currentLocation();` викликається лише раз до циклу; `line`/`column`/`previous_was_CR` не скидаються у `mainlexer()` |
| L-02 | `compiler/tkc_frontend/common/sourcepos.hxx` | `line` і `column` не мають ініціалізаторів за замовчуванням |
| L-03 | `tkc_global_object_register/src/global_symbol_table.cxx` | Нескінченний цикл при колізії ID: `while (find != objects.end()) { id = generate_id(); }` ніколи не оновлює `find` |
| L-04 | `tkc_diagnostics/src/throw_diagnostic.cxx` | Багатосимвольний літерал `': '` друкує ціле число замість `": "` |
| L-05 | `tkc_diagnostics/src/diagnostic_code_generator.cxx` | При колізії коду викликає `generate_code()` рекурсивно без повернення результату; `static std::vector` у заголовку створює копії на кожен TU |
| L-06 | `semantic/analyzer/variables.cxx` | Перевірка часу життя посилання (`targetLifetime > symbols.currentScopeDepth()`) розміщена всередині `if (!isLValue(*variable.initializer))` |
| L-07 | `semantic/analyzer/expressions.cxx` | `newExpr` відхиляє `ptr void` (відсутнє `!allocatedType.isPtr`); перевірка не-ref аргументів `callExpr` не розгортає `argumentType.valueType()` |
| L-08 | `semantic/analyzer/statements.cxx` | `returnstmt` перевіряє `currentReturnType.kind == typekind::VOID` замість `isVoid(currentReturnType)`, відхиляючи значення з функцій `ptr void`; повернення `int&` відхиляє глобальний не-ref `int` |
| L-09 | `semantic/type/type.cxx` | `tktype::isCompatible(INVALID, INVALID)` повертає `true` |
| L-10 | `ir/ir.cxx` | `verifyBlock()` не має `case IRcode::ALLOC:` чи `case IRcode::FREE:`, відхиляючи кожен блок із heap-операціями; `verifyFunction()` вкладає `switch` для `ALLOC`/`FREE` усередину `if (instruction.opcode == IRcode::RET)` (мертвий код) |
| L-11 | `safetifier/state/src/pointer.cpp` | `switch` у `getPointerState()` пропускає `case AllocationState::UNKNOWN:` (тому `{LIVE, UNKNOWN}` повертає `VALID`); перевірка `DANGLING` виконується до `mayBeNull` |
| L-12 | `safetifier/state/src/memory_state_merging.cpp` | `mergeAllocation(UNKNOWN, LIVE)` дає `MAYBE_FREED`; `mergeAllocation(nullopt, nullopt)` залишає `id` неініціалізованим; односторонні ключі копіюються як є; ID алокацій `ALLOC` у гілках можуть колізувати |
| L-13 | `safetifier/cfg/analysis/dataflow/solver/solver.cxx` | `oldOut` за замовчуванням `MemoryState{}`, що пропускає `setExitState` для порожніх вихідних блоків; `ALLOC` у циклах монотонно збільшує `nextAllocationId`, ризикуючи нескінченним циклом |
| L-14 | `safetifier/sair/analyses/uaf/uaf.cxx` | `STORE` в `analyzeInstruction` має зміщену `{`, що робить валідний `STORE` UB; `CALL` має зміщену `{` і завжди повертає `SAFE`; `analyzeCall` повертає `HAVE_UNKOWNS` для викликів із 0 аргументами |
| L-15 | `safetifier/sair/analyses/uaf/uaf_methods.h` і `uaf.cxx` | `getAllocationState(AllocationId id)` фактично трактує параметр як `VariableId` для пошуку вказівника |

## 4. Невикористані / незавершені заготовки

- `tokenType::mut` (токенізується, але не парситься й не перевіряється)
- `VariableExpr::target` (ніколи не встановлюється і не читається)
- `analyzer::insideFunction`, `analyzer::loopDepth` (ніколи не читаються)
- `IRBuilder::nextBlockID` (ніколи не інкрементується і не читається)
- `dataflowAnalysis::transferAllocation`, `transferDeallocation`, `transferAssignment`, `transferPointerAssignment`, `transferReference` (ніколи не викликаються з `transferInstruction`)
- `safetifier/borrow/MemoryModel/state.h` (не в CMake, без реалізації)
- `FreeInfo`, `UAFDiagnostic`, `analyzeUAF::messtype` (ніколи не створюються/не використовуються)
- `cmake/compiler_options.cmake` `set_compiler_options()` (ніколи не викликається)
- `compiler/tkc_diagnostics/` (ніколи не викликається з інших підсистем)

## 5. Раніше задокументовані дефекти, які вже виправлено

- `SourceLocation` / `source_location`: більше не є неініціалізованим посиланням `spos` із приватним конструктором.
- `parser::isHeapAllocationDeclaration()`: тепер реалізовано в `parser/src/memory.cxx`.
- Шлях Windows у `SourceLoader::standardLibraryRoot()`: тепер використовує сирий рядковий літерал `R"(C:\.TKlang\tklib\stdlib)"`.
- Регістр `#include` у `test_source_loader.cxx` та фікстура `main.tk`: `#include "source/source_loader.hxx"` у нижньому регістрі, а `start;`, `middle;`, `end;` розкоментовані.
- Шляхи `#include` у `safetifier/cfg/`: тепер відповідають перенесеному каталогу `safetifier/cfg/`.
- Fallthrough у `switch` всередині `analyzeCall()`: виправлено за допомогою `continue;` у кожній гілці (і тип повернення змінено на `uaf_results`).
- `diagnostics::throw_diagnostic`: тепер реалізовано в `src/throw_diagnostic.cxx`.

---

**Пов’язані матеріали:** [Індекс розробки](index.md) · [Система збирання](build-system.md) · [Тестування](testing.md) · [Індекс документації](../index.md)
