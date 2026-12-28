# Технічна документація TK Language

**Мова:** Українська | [English](../en/index.md)

---

## 1. Вступ

Це технічна база знань для **TK Language** та її компіляторної інфраструктури **`tkc`**, призначена для розробників компілятора та контриб’юторів репозиторію.

Кожне твердження в цій документації перевірено за поточним деревом сирцевого коду C++20, заголовковими файлами, конфігурацією CMake та тестами в цьому репозиторії. Якщо старіші проєктні матеріали (`ARCHITECTURE.md`, `README.md`, `docs/examples.md`) розходяться з кодом, єдиним першоджерелом істини вважається поточна реалізація.

## 2. Карта репозиторію

| Каталог / Файл | Призначення |
|---|---|
| [`compiler/tkc_frontend/`](frontend/index.md) | Введення/виведення файлів, `SourceLocation`, `SourceLoader`, `lexer`, AST, рекурсивно-низхідний `parser` та модульні тести фронтенду |
| [`compiler/tkc_global_object_register/`](global-object-register/index.md) | Глобальний реєстр об’єктів (GOR / стара назва GST), що зіставляє `gor::ObjectID` із `{types, SourceLocation}` |
| [`compiler/tkc_static_analysis/semantic/`](semantic/index.md) | Семантична система типів, модель символів, `smbTable` з областями видимості, AST `analyzer` |
| [`compiler/tkc_static_analysis/safetifier/`](safetifier/index.md) | Абстрактний `MemoryState`, `MemoryStateMerger`, заготовка `borrow/`, `cfg/` (рушій CFG, dataflow, розв’язувач) та `sair/analyses/uaf/` |
| [`compiler/tkc_ir_middleend/`](intermediate-representation/index.md) | Модель даних IR, `IRBuilder`, `alloc_free.cxx`, структурний верифікатор |
| [`compiler/tkc_diagnostics/`](diagnostics/index.md) | Переліки діагностики (`subsystem`, `level`), `diagnostic_info`, `diagnostic_code_gen`, `throw_diagnostic` |
| `include/` | 11 збірних заголовкових файлів (`cfg.hxx`, `diagnostic.hxx`, `gor.hxx`, `ir.hxx`, `lexer.hxx`, `ms.hxx`, `parser.hxx`, `sair.hxx`, `semantic.hxx`, `source.hxx`, `uaf_analysis.hxx`) |
| `cmake/` | Спільні прапорці попереджень та оптимізації GCC (`compiler_options.cmake`) |
| `CMakeLists.txt` | Коренева конфігурація CMake 3.20 / C++20 |
| `eco.toml` | Метадані проєкту та декларативні прапорці стану компонентів/можливостей |

*(Примітка: модульні тести знаходяться всередині `compiler/tkc_frontend/{common,lexer,parser}/tests/`; кореневого каталогу `tests/` немає.)*

## 3. Перевірений статус реалізації

> **Важливо:** Репозиторій містить модульні основи статичних бібліотек і реалізації окремих компонентів. У ньому наразі **немає** виконуваного драйвера компілятора, проходу зниження AST до IR, бекенду генерації коду, завершеного аналізатора витоків пам’яті чи підключеного наскрізного конвеєра компіляції.

| Підсистема / Компонент | Перевірений статус | Примітки |
|---|---|---|
| Фронтенд — Common (`file`, `sourcepos.hxx`) | Реалізовано | `SourceLocation` підтримує конструювання за замовчуванням і копіювання; глобал `inline SourceLocation source_location;` |
| Фронтенд — `SourceLoader` | Реалізовано (з розбіжністю виклику) | Розгортання `inc`/`use`; шлях Windows виправлено на `R"(C:\.TKlang\tklib\stdlib)"`; усе ще викликає `lexer::mainlexer(source)` з 1 аргументом |
| Фронтенд — `lexer` | Реалізовано (з дефектами) | Сканує ключові слова, ідентифікатори, числа, рядки, символи, оператори, коментарі `//`; дубль `std::string src;`, перевернуте `source_name = filename;`, `tokenLocation` виставляється один раз до циклу; `mut` токенізується, але не парситься |
| Фронтенд — AST (`exprs.hxx`, `stmts.hxx`) | Реалізовано | Ієрархії `Expr` і `stmt` із володінням через `std::unique_ptr`; `varDeclStmt`, `parameters`, `fnstmt` містять `gor::ObjectID id` |
| Фронтенд — `parser` | Реалізовано | Розділено на `expressions.cxx`, `memory.cxx`, `statements.cxx`; `isHeapAllocationDeclaration()` і `isPostfixDereference()` реалізовано; реєструє оголошення у `global_object_register` |
| Глобальний реєстр об’єктів (`tkc_global_object_register/`) | Початкова основа (з дефектами) | Заголовок використовує `gor::ObjectID`/`GOR`, але `src/global_symbol_table.cxx` досі містить `gst::ObjectID`/`global_symbol_table_methods::`; не-`inline` глобал |
| Семантика — Система типів (`type.hxx`, `type.cxx`) | Реалізовано | Рекурсивний `Type` з `isPtr`, `isRef`, `pointeeType` та `tktype::isCompatible` |
| Семантика — Символи та області видимості (`symbol.*`, `smb.*`) | Реалізовано | Стек хеш-мап; відстежує `scopeDepth` і `referentScopeDepth` |
| Семантика — `analyzer` | Реалізовано (з дефектами) | Перевіряє оголошення, вирази, інструкції, `main`, шляхи повернення; логічні помилки в гілці посилань `analyzeVariable` |
| IR — Модель даних (`ir.hxx`) | Реалізовано | `IRModule`, `IRFunction`, `BasicBlock`, `IRInstruction`, `IRValue`, `IRType`, `IRConst` |
| IR — `IRBuilder` (`ir.cxx`, `alloc_free.cxx`) | Реалізовано (з дефектами) | `verifyBlock` відхиляє `ALLOC`/`FREE`; недосяжний `switch` для `ALLOC`/`FREE` усередині `if (RET)` у `verifyFunction` |
| Safetifier — `MemoryState` (`state/`) | Реалізовано | Монотонний `AllocationId`, таблиці алокацій і вказівників, `freeAllocation`, `getPointerState` |
| Safetifier — `MemoryStateMerger` | Реалізовано | Об’єднання станів алокацій і вказівників, перевантаження з `std::optional` |
| Safetifier — Borrow (`borrow/MemoryModel/state.h`) | Лише заготовка заголовка | Визначає `BorrowKind`, `BorrowInfo`, `borrowState`, `state`; не підключено в CMake |
| Safetifier — CFG (`safetifier/cfg/`) | Реалізовано (з дефектом) | Перенесено з `sair/` у `safetifier/cfg/`; дубльовані `inline`-визначення `worklist` у `cfg.hxx` |
| Safetifier — Dataflow і розв’язувач (`safetifier/cfg/analysis/dataflow/`) | Реалізовано | BFS-досяжність, RPO, функції `transfer*`, ітеративний `DataFlowSolver` із worklist |
| Safetifier — SAIR UAF (`safetifier/sair/analyses/uaf/`) | Частково (з дефектами) | `analyzeCall` повертає `uaf_results` (fallthrough у `switch` виправлено); помилки дужок/UB лишаються в `analyzeInstruction` для `STORE` і `CALL`; аналізатора витоків немає |
| Діагностика (`tkc_diagnostics/`) | Початкова основа (з дефектами) | Додано `subsystem::none`, поле `object` та `src/throw_diagnostic.cxx` (багатосимвольний літерал `': '`); помилка колізії в `generate_code()` |
| Limits, Temp, ODS | Лише заплановано | Описано в `README.md` і `docs/examples.md`; реалізація в `compiler/` відсутня |
| Бекенд / генерація коду | Лише заплановано | У репозиторії відсутній |

## 4. Навігація

### Підсистеми

- [Архітектура](architecture/index.md) — Цільова та фактична архітектура, межі модулів, потік даних, еволюція репозиторію
- [Довідник мови](language/index.md) — Перевірена граматика EBNF, реалізований синтаксис, типи, модель пам’яті та порівняння із запланованими можливостями
- [Фронтенд](frontend/index.md) — Робота з файлами, `SourceLocation`, `SourceLoader`, `lexer`, AST і `parser`
- [Глобальний реєстр об’єктів](global-object-register/index.md) — `GOR`, `gor::ObjectID`, `object` і `types`
- [Семантичний аналіз](semantic/index.md) — Система типів, таблиця символів, області видимості, `analyzer`, вирази, інструкції та змінні
- [Проміжне представлення (IR)](intermediate-representation/index.md) — Модель даних IR, `IRBuilder` і верифікація IR
- [Safetifier і SAIR](safetifier/index.md) — Повторно використовувана модель пам’яті, злиття станів, заготовка borrow, рушій CFG, розв’язувач dataflow та аналіз UAF
- [Діагностика](diagnostics/index.md) — Таксономія діагностики, генератор кодів та `throw_diagnostic`
- [Розробка, збирання й тестування](development/index.md) — Цілі CMake, опції компілятора, набір тестів CTest і зведений реєстр перевірених проблем

### Довідкові матеріали

- [Двомовний глосарій (EN ↔ UK)](glossary.md)
- [Зведений каталог перевірених проблем](development/verified-issues.md)
- [Концептуальні приклади мови (`docs/examples.md`)](../examples.md) *(примітка: містить заплановані концепції)*

## 5. Методологія перевірки

Усі сторінки документації звірено безпосередньо з файлами `.hxx`, `.h`, `.cxx`, `.cpp`, `CMakeLists.txt` і тестами репозиторію. Успішне збирання чи проходження тестів **не** стверджується без фактичного запуску; натомість дефекти компіляції та логіки, видимі при аналізі сирцевого коду, явно задокументовано з посиланням на файли й ідентифікатори.

---

**Пов’язані матеріали:** [Архітектура](architecture/index.md) · [Глосарій](glossary.md) · [English version](../en/index.md)
