# Огляд архітектури

**Мова:** Українська | [English](../../en/architecture/overview.md)

---

## 1. Вступ

`tkc` структуровано як модульне дерево бібліотек компілятора на C++20, поділене на п’ять каталогів верхнього рівня у `compiler/`:

- `compiler/tkc_frontend/` — отримання вихідних файлів, токенізація, визначення AST, рекурсивно-низхідний парсинг та модульні тести фронтенду.
- `compiler/tkc_global_object_register/` — Глобальний реєстр об’єктів (GOR / стара назва GST), що зіставляє `gor::ObjectID` із `{types, SourceLocation}`.
- `compiler/tkc_static_analysis/` — семантичний аналіз рівня AST (`semantic/`) і статична інфраструктура безпеки пам’яті (`safetifier/`, яка містить `state/`, `borrow/`, `cfg/` та `sair/`).
- `compiler/tkc_ir_middleend/` — проміжне представлення, незалежне від синтаксису (`ir/`).
- `compiler/tkc_diagnostics/` — спільні метадані діагностики, генерація випадкових кодів помилок і форматування консольного виводу.

## 2. Призначення та відповідальності

Архітектура має на меті підтримувати чіткі межі представлень:

1. **Вихідний текст → Токени:** обробляється `file`, `SourceLoader` та `lexer`.
2. **Токени → AST:** обробляється `parser`, який створює вузли `program`, `stmt` і `Expr`, одночасно реєструючи оголошення в `global_object_register`.
3. **Валідація AST:** обробляється `semantic` (`analyzer`, `Type`, `symbol`, `smbTable`).
4. **Представлення IR:** обробляється `tkc_ir_middleend` (`IRModule`, `IRFunction`, `BasicBlock`, `IRInstruction`, `IRBuilder`).
5. **Аналіз безпеки пам’яті:** обробляється `safetifier/state` (повторно використовувана абстрактна модель пам’яті), `safetifier/cfg` (CFG/dataflow/розв’язувач) і `safetifier/sair/analyses/uaf` (перевірки UAF).
6. **Діагностика:** базова реалізація у `tkc_diagnostics` (`throw_diagnostic.cxx` і `diagnostic_code_generator.cxx`).

## 3. Архітектура

### 3.1 Перевірений граф реалізованих компонентів

Суцільні стрілки показують перевірені залежності `#include` або типів у поточному дереві коду. Пунктирні стрілки позначають **відсутні** етапи конвеєра, які ще **не** реалізовані.

```mermaid
flowchart TD
    SPOS["common/sourcepos.hxx (SourceLocation / source_location)"] --> FILE["common/file (file)"]
    SPOS --> LEX["lexer (lexer, token, tokenType)"]
    SPOS --> GOR["tkc_global_object_register (GOR, gor::ObjectID, object)"]
    GOR --> DIAG["tkc_diagnostics"]
    GOR --> AST["ast (Expr, stmt, typeinfo, program)"]
    GOR --> PARSER["parser (parser)"]
    FILE --> SL["common/source (SourceLoader)"]
    LEX --> SL
    LEX --> AST
    LEX --> PARSER
    AST --> PARSER
    AST --> SEM["semantic (analyzer, Type, symbol, smbTable)"]
    IR["tkc_ir_middleend (IRModule, IRFunction, IRBuilder)"] --> SAIR_CFG["safetifier/cfg"]
    STATE["safetifier/state (MemoryState, MemoryStateMerger)"] --> SAIR_CFG
    STATE --> BORROW["safetifier/borrow/MemoryModel/state.h (лише заголовок)"]
    IR --> SAIR_UAF["safetifier/sair/analyses/uaf (analyzeUAF)"]
    STATE --> SAIR_UAF
    SAIR_CFG --> SAIR_UAF

    SEM -. "НЕ РЕАЛІЗОВАНО: AST→IR lowering" .-> IR
    SAIR_UAF -. "НЕ РЕАЛІЗОВАНО: backend / codegen" .-> BACKEND["Цільовий бекенд (заплановано)"]
```

### 3.2 Розмежування між Safetifier і SAIR

- **Safetifier** (`compiler/tkc_static_analysis/safetifier/`) — повторно використовувана бібліотека аналізу безпеки пам’яті з абстрактною моделлю пам’яті (`state/`), злиттям станів, заготовкою borrow (`borrow/`) та рушієм CFG/dataflow (`cfg/`).
- **SAIR** (*Semantic Analysis for Intermediate Representation*, `safetifier/sair/`) містить аналізи, специфічні для IR — наразі `sair/analyses/uaf/`.

## 4. Внутрішня реалізація

### 4.1 Незалежність представлень

TK Language підтримує **три окремі представлення типів** без автоматичного зв’язку:

| Рівень | Представлення типу | Розташування |
|---|---|---|
| AST (синтаксичний) | `struct typeinfo { token baseType; unsigned pointerDepth; bool isref; }` | `compiler/tkc_frontend/ast/exprs.hxx` |
| Семантичний | `struct Type { typekind kind; bool isPtr; bool isRef; std::shared_ptr<Type> pointeeType; }` | `compiler/tkc_static_analysis/semantic/type/type.hxx` |
| IR | `enum class IRType { VOID, I8, I16, I32, I64, F32, F64, PTR }` | `compiler/tkc_ir_middleend/ir/ir.hxx` |

Перетворення з `typeinfo` у `Type` реалізовано в `analyzer::resolvetype()`. Перетворення з `Type` в `IRType` **не** реалізовано, оскільки зниження AST до IR ще відсутнє.

### 4.2 Модель володіння між підсистемами

| Компонент | Патерн володіння | Ризик / Інваріант |
|---|---|---|
| AST (`Expr`, `stmt`, `program`) | Ексклюзивне володіння через `std::unique_ptr` (`ExprPtr`, `stmtptr`) | Безпечне знищення дерева; оголошення зберігають `gor::ObjectID` |
| `parser` | Неволодіючий `std::vector<token>* tokens` | Викликач має тримати вектор токенів живим під час `mainparse()` |
| `Type` | Спільне володіння через `std::shared_ptr<Type> pointeeType` | Використання як незмінних значень; рекурсивні рівність і форматування |
| `GOR` (`global_object_register`) | Не-`inline` глобальний екземпляр у заголовку | **Дефект:** порушення ODR у кількох TU; розбіжність імен заголовок/реалізація |
| `IRBuilder` | Неволодіючий `IRModule* module` | Викликач має тримати `IRModule` живим і уникати висячих вказівників |
| `cfg::control_flow_graph` | Неволодіючий `const IRFunction* function` | `function` та її `blocks` мають пережити CFG і не реаллокуватися |
| `analyzeUAF` | Неволодіюче змінне посилання `MemoryState& memory` | Викликач має тримати `MemoryState` живим; частина методів ігнорує `this->memory` і бере окремий `const MemoryState&` |
| `SourceLocation` | Глобальний `inline SourceLocation source_location;` | Конструюється за замовчуванням і копіюється; `line`/`column` без ініціалізаторів |

## 5. Публічний API та інтерфейси

Збірні заголовкові файли у `include/` (11 файлів):

- `include/cfg.hxx` → `safetifier/cfg/...`
- `include/diagnostic.hxx` → `tkc_diagnostics/{diagnostics_definitions,diagnostic_types}.hxx`
- `include/gor.hxx` → `tkc_global_object_register/{global_object_register,types}.hxx`
- `include/ir.hxx` → `tkc_ir_middleend/ir/{ir,ir_methods}.hxx`
- `include/lexer.hxx` → `tkc_frontend/lexer/{lexer,tokens}.hxx`
- `include/ms.hxx` → `memory_state_merging.h` *(дефект: підключено двічі, пропущено `memory_state.h`)*
- `include/parser.hxx` → `tkc_frontend/parser/parser.hxx` *(без префікса `compiler/`)*
- `include/sair.hxx` → застарілі `safetifier/sair/cfg/...` + `sair/analyses/uaf/...`
- `include/semantic.hxx` → `semantic/{analyzer,type,symboltable,symbol}/...`
- `include/source.hxx` → `tkc_frontend/common/{file,source}/...` *(без префікса `compiler/`)*
- `include/uaf_analysis.hxx` → `safetifier/sair/analyses/uaf/{uaf_state,uaf_methods}.*`

## 6. Приклади та сценарії використання

Оскільки у репозиторії немає виконуваного драйвера компілятора з `main()`, підсистеми наразі викликаються безпосередньо як бібліотеки (як показано в `compiler/tkc_frontend/{common,lexer,parser}/tests/`). Див. [Потік даних і конвеєр](data-flow-and-pipeline.md).

## 7. Обмеження

- **Немає драйвера компілятора:** Відсутній CLI-бінарник (`tkc`), який поєднує етапи.
- **Немає зниження AST→IR:** `tkc_frontend` / `semantic` і `tkc_ir_middleend` повністю від’єднані.
- **Немає інтеграції діагностики:** Фронтенд, семантичний аналізатор, `IRBuilder` і SAIR повідомляють помилки через `std::cerr` або винятки C++ замість `tkc_diagnostics`.
- **Немає бекенду:** Генерація цільового коду (x86_64, ARM64) відсутня.
- **Розсинхронізація системи збирання:** Див. [Система збирання](../development/build-system.md) та [Перевірені проблеми](../development/verified-issues.md).

---

**Пов’язані матеріали:** [Індекс архітектури](index.md) · [Потік даних і конвеєр](data-flow-and-pipeline.md) · [Еволюція репозиторію](repository-evolution.md) · [Перевірені проблеми](../development/verified-issues.md)
