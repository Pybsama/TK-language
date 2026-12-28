# Парсер

**Мова:** Українська | [English](../../en/frontend/parser.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/parser/{parser.hxx, src/expressions.cxx, src/memory.cxx, src/statements.cxx}`  
**Ціль CMake:** `tkc_frontend` (`compiler/tkc_frontend/CMakeLists.txt`)  
**Збірний заголовок:** `include/parser.hxx` *(примітка: підключає `"tkc_frontend/parser/parser.hxx"` без префікса `compiler/`)*

`parser` — це написаний вручну рекурсивно-низхідний парсер, який приймає неволодіючий вказівник `std::vector<token>*`, що завершується `tokenType::eof`, реєструє оголошені функції, параметри та змінні в `global_object_register` і будує AST типу `program`.

## 2. Призначення та відповідальності

- Перевіряти передумови потоку токенів у конструкторі.
- Відхиляти нерозгорнуті директиви `USE`/`INC`.
- Парсити оголошення (`fn`, змінні, алокації в купі), інструкції (`if`, `while`, `for`, `return`, блоки, вирази), типи (глибина `ptr`, базовий тип, необов’язковий `&`) і вирази з урахуванням пріоритетів, включно з постфіксним розіменуванням `p*`, `new T(e)` та `delete u`.
- Реєструвати об’єкти `Function`, `Parameter` та `Variable` у `global_object_register` (`gor::ObjectID`).
- Гарантувати структурний прогрес у `mainparse()`.

## 3. Архітектура

Реалізація розділена на три файли:
- `src/expressions.cxx` — конструктор, навігація по токенах, парсинг типів (`parseType`, `isTypeStart`), перевірка цілі присвоєння та всі методи пріоритету виразів.
- `src/memory.cxx` — `isHeapAllocationDeclaration()`, `heapAllocationDeclaration()` та `isPostfixDereference()`.
- `src/statements.cxx` — `expressionStatement`, `returnStatement`, `whileStatement`, `ifStatement`, `forStatement`, `statement`, `functionDeclaration`, `variableDeclaration`, `declaration`, `blockStatement` та `mainparse`.

Конструктор перевіряє три інваріанти:
1. `tokens != nullptr` (інакше викидає `std::invalid_argument("Parser received nullptr")`).
2. `!tokens->empty()` (інакше викидає `std::invalid_argument("Parser received empty token vector")`).
3. `tokens->back().TokenType == tokenType::eof` (інакше викидає `std::invalid_argument("Token stream must end with EOF")`).

```mermaid
flowchart TD
    MAIN["mainparse()"] --> DECL["declaration()"]
    DECL --> DIR{"USE або INC?"}
    DIR -- Так --> THROW["throw runtime_error"]
    DIR -- Ні --> HEAP{"isHeapAllocationDeclaration()"}
    HEAP -- Так --> HDECL["heapAllocationDeclaration() (memory.cxx)"]
    HEAP -- Ні --> FN{"match(FNTYPE)"}
    FN -- Так --> FDECL["functionDeclaration()"]
    FN -- Ні --> VAR{"isTypeStart() || check(Const)"}
    VAR -- Так --> VDECL["variableDeclaration()"]
    VAR -- Ні --> STMT["statement()"]
    STMT --> IF["ifStatement"]
    STMT --> WH["whileStatement"]
    STMT --> FR["forStatement"]
    STMT --> RT["returnStatement"]
    STMT --> BL["blockStatement"]
    STMT --> EX["expressionStatement"]
```

## 4. Внутрішня реалізація

### 4.1 Ланцюжок пріоритету виразів (`src/expressions.cxx`)

`expression()` → `assignment()` → `logicalOr()` → `logicalAnd()` → `equality()` → `comparison()` → `term()` → `factor()` → `unary()` → `call()` → `primary()`.

Ключові деталі:
- **`assignment()`:** парсить `logicalOr()`, перевіряє `=`, `+=`, `-=`, `*=`, `/=`, валідує ціль через `isAssignmentTarget(*expr)` і рекурсивно викликає `assignment()` (права асоціативність).
- **`isAssignmentTarget()`:** дозволяє `VariableExpr`, `UnaryExpr` з `tokenType::MULTIPLY`, або `groupingExpr`, що рекурсивно обгортає допустиму ціль присвоєння.
- **`unary()`:**
  - `new T(expr)`: парсить тип через `parseType()`, відхиляє `void` з `pointerDepth == 0` і посилання (`isref`), споживає `( expr )`, повертає `newExpr`.
  - `delete operand`: рекурсивно парсить `unary()`, повертає `delExpr`.
  - `!`, `-`, `+`, `&`, `*`: рекурсивно парсить `unary()`, повертає `UnaryExpr`.
- **`call()`:** у циклі обробляє виклики `( args )` і постфіксне розіменування `*`, обмежене `isPostfixDereference()`.

### 4.2 Помічники роботи з пам’яттю (`src/memory.cxx`)

- **`isHeapAllocationDeclaration()`:** перевіряє, що `tokens[current]` — це `tokenType::New`, пропускає всі `tokenType::ptr`, і повертає `true`, лише якщо після базового типу йде `tokenType::IDENTIFIER` (відрізняючи `new int x = 42;` від `new int(42)`).
- **`heapAllocationDeclaration()`:** парсить `allocatedType`, відхиляє `isref` і не-вказівниковий `void`, споживає `IDENTIFIER '=' expression ';'`, **збільшує `allocatedType.pointerDepth` на 1**, реєструє `{types::Variable, name.location}` у `global_object_register` і повертає `varDeclStmt` із `isHeapAllocated = true`.
- **`isPostfixDereference()`:** повертає `true`, лише якщо `tokens[current]` — це `MULTIPLY`, а `tokens[current + 1]` належить `{ ;, ), }, ,, eof, =, +=, -=, *=, /=, +, -, /, ==, !=, <, >, <=, >=, &&, || }`.

### 4.3 Обробка помилок і складність

- Синтаксичні помилки негайно викидають `std::runtime_error` (без відновлення після помилки чи синхронізації).
- `mainparse()` перевіряє `if (current == start)` після кожного `declaration()`, щоб уникнути нескінченних циклів.
- `forStatement()` дозволяє ініціалізатор-оголошення змінної (яке саме споживає `;`), ініціалізатор-вираз (явно споживає `;`) або порожню `;`.
- **Складність:** Лінійна $O(n)$ для плоских інструкцій і виразів; у найгіршому випадку глибина рекурсії пропорційна вкладеності.

## 5. Публічний API та інтерфейси

| Символ | Видимість | Сигнатура |
|---|---|---|
| `parser::parser` | Public | `parser(std::vector<token>* tokens)` |
| `parser::mainparse` | Public | `program mainparse()` |

Усі інші допоміжні методи (`declaration`, `statement`, `expression`, `parseType`, `isTypeStart`, `isAssignmentTarget`, `heapAllocationDeclaration`, `isHeapAllocationDeclaration`, `isPostfixDereference`) є `private`.

## 6. Приклади та сценарії використання

```cpp
SourceLoader loader;
std::vector<token> tokens = loader.load("program.tk");
parser p(&tokens);
program ast = p.mainparse();
```

Зауважте, що `new int value = 42;` парситься через `heapAllocationDeclaration()` (створює `varDeclStmt` з `isHeapAllocated = true`), тоді як `new int(42)` парситься через `parser::unary()` (створює `newExpr`).

## 7. Обмеження

- **Залежить від GOR:** Лінкування потребує `tkc_gst` (який наразі має розбіжність між заголовком і реалізацією; див. [Глобальний реєстр об’єктів](../global-object-register/index.md)).
- **Немає відновлення після помилок:** Перша синтаксична помилка перериває парсинг винятком без позиції діагностики.
- **Немає підтримки `mut`:** `tokenType::mut` ніде не перевіряється в `parseType()`, `variableDeclaration()` чи `functionDeclaration()`.
- **Немає `const` для параметрів функцій** (лише `variableDeclaration()` приймає `Const`).
- **Неоднозначність постфіксного `*`:** Ланцюжок `p**` або множення одразу після `p* * 2` не розпізнаються як постфіксне розіменування.
- **Загальне повідомлення про помилку:** `consume()` завжди викидає `"unexpected token"` без зазначення очікуваного чи фактичного токена.
- **Дефект лінкування тесту:** `compiler/tkc_frontend/CMakeLists.txt` лінкує `parser_test` із видаленою ціллю `tkc_parser` замість `tkc_frontend`.

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [AST](ast.md) · [Лексер](lexer.md) · [Глобальний реєстр об’єктів](../global-object-register/index.md) · [Граматика та синтаксис](../language/grammar-and-syntax.md) · [Перевірені проблеми](../development/verified-issues.md)
