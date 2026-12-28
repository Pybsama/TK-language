# Абстрактне синтаксичне дерево (AST)

**Мова:** Українська | [English](../../en/frontend/ast.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/ast/{ast,exprs,stmts}.hxx`  
**Модель збирання:** Лише заголовкові файли (header-only)

AST визначає синтаксичне дерево, яке будується `parser` і споживається `semantic::analyzer`. Воно повністю незалежне від `semantic::Type` та `IRModule`, а оголошення (`varDeclStmt`, `parameters`, `fnstmt`) пов’язує з глобальним реєстром об’єктів через `gor::ObjectID`.

## 2. Призначення та відповідальності

- Представляти вирази, інструкції, оголошення та синтаксичні типи (`typeinfo`) мови TK.
- Гарантувати детерміноване володіння деревом через `std::unique_ptr`.
- Зберігати токени (`token`) та ідентифікатори об’єктів GOR (`gor::ObjectID`) на оголошеннях.

## 3. Архітектура

```mermaid
classDiagram
    class Expr { <<abstract>> +~Expr() }
    class LiteralExpr { +token value }
    class VariableExpr { +ExprPtr target +token name }
    class BinaryExpr { +ExprPtr left +token op +ExprPtr right }
    class UnaryExpr { +token op +ExprPtr right }
    class groupingExpr { +ExprPtr expression }
    class assignmentExpr { +ExprPtr target +token op +ExprPtr value }
    class callExpr { +ExprPtr callee +vector~ExprPtr~ arguments }
    class newExpr { +typeinfo allocatedType +ExprPtr initializer }
    class delExpr { +ExprPtr operand }
    Expr <|-- LiteralExpr
    Expr <|-- VariableExpr
    Expr <|-- BinaryExpr
    Expr <|-- UnaryExpr
    Expr <|-- groupingExpr
    Expr <|-- assignmentExpr
    Expr <|-- callExpr
    Expr <|-- newExpr
    Expr <|-- delExpr

    class stmt { <<abstract>> +~stmt() }
    class Blockstmt { +vector~stmtptr~ statements }
    class Ifstmt { +ExprPtr condition +stmtptr thenBranch +stmtptr elseBranch }
    class varDeclStmt { +gor::ObjectID id +token name +typeinfo type +ExprPtr initializer +bool isconst +bool isHeapAllocated }
    class whileStmt { +ExprPtr condition +stmtptr body }
    class expressionstmt { +ExprPtr expression }
    class forStmt { +stmtptr initializer +ExprPtr condition +ExprPtr increment +stmtptr body }
    class returnstmt { +ExprPtr value }
    class fnstmt { +gor::ObjectID id +token name +typeinfo returnType +vector~parameters~ parameters +vector~stmtptr~ body }
    stmt <|-- Blockstmt
    stmt <|-- Ifstmt
    stmt <|-- varDeclStmt
    stmt <|-- whileStmt
    stmt <|-- expressionstmt
    stmt <|-- forStmt
    stmt <|-- returnstmt
    stmt <|-- fnstmt
```

## 4. Внутрішня реалізація

### 4.1 Псевдоніми володіння

- `using ExprPtr = std::unique_ptr<Expr>;`
- `using stmtptr = std::unique_ptr<stmt>;`

Обидва базові класи `Expr` і `stmt` оголошують `virtual ~...() = default;`, що дозволяє поліморфну диспетчеризацію через `dynamic_cast` у `parser::isAssignmentTarget`, `analyzer::analyzeExpression`, `analyzer::analyzeStatement`, `analyzer::entryPoint` та `analyzer::statementAlwaysReturns`.

### 4.2 Синтаксичний дескриптор типу (`typeinfo`)

```cpp
struct typeinfo {
    token baseType;
    unsigned pointerDepth = 0;
    bool isref = false;
};
```

- `pointerDepth` кодує кількість префіксів `ptr` (`ptr ptr int` → `pointerDepth = 2`).
- `isref` кодує кінцевий символ `&`.

### 4.3 Вузли виразів (`exprs.hxx`)

| Вузол | Поля | Примітки |
|---|---|---|
| `LiteralExpr` | `token value` | Зберігає `INTEGER_LITERAL`, `FLOAT_LITERAL`, `STRING_LITERAL`, `CHAR_LITERAL`, `TRUE`, `FALSE`, `NULLPTR` |
| `VariableExpr` | `ExprPtr target; token name;` | `target` ніколи не заповнюється `parser` (невикористане поле) |
| `BinaryExpr` | `ExprPtr left; token op; ExprPtr right;` | Для арифметики, порівнянь, рівності, `&&`, `||` |
| `UnaryExpr` | `token op; ExprPtr right;` | Для `!`, `-`, `+`, `&`, префіксного `*` **та** постфіксного `*` |
| `groupingExpr` | `ExprPtr expression;` | Зберігає дужки `(expr)` |
| `assignmentExpr` | `ExprPtr target; token op; ExprPtr value;` | Обробляє `=`, `+=`, `-=`, `*=`, `/=` |
| `callExpr` | `ExprPtr callee; std::vector<ExprPtr> arguments;` | Виклики функцій |
| `newExpr` | `typeinfo allocatedType; ExprPtr initializer;` | `new T(expr)` |
| `delExpr` | `ExprPtr operand;` | `delete expr` |

### 4.4 Вузли інструкцій та верхнього рівня (`stmts.hxx`)

| Вузол | Поля | Примітки |
|---|---|---|
| `Blockstmt` | `std::vector<stmtptr> statements;` | `{ ... }` |
| `Ifstmt` | `ExprPtr condition; stmtptr thenBranch; stmtptr elseBranch;` | `elseBranch` може бути `nullptr` |
| `varDeclStmt` | `gor::ObjectID id; token name; typeinfo type; ExprPtr initializer; bool isconst = false; bool isHeapAllocated = false;` | `isHeapAllocated` встановлюється `heapAllocationDeclaration()`; `id` призначається через GOR |
| `whileStmt` | `ExprPtr condition; stmtptr body;` | `while (cond) body` |
| `expressionstmt` | `ExprPtr expression;` | `expr;` |
| `forStmt` | `stmtptr initializer; ExprPtr condition; ExprPtr increment; stmtptr body;` | Будь-яке з полів `initializer`, `condition`, `increment` може бути `nullptr` |
| `returnstmt` | `ExprPtr value;` | `value` дорівнює `nullptr` для `return;` |
| `parameters` | `gor::ObjectID id; typeinfo type; token name;` | Елемент усередині `fnstmt::parameters`; `id` призначається через GOR |
| `fnstmt` | `gor::ObjectID id; token name; typeinfo returnType; std::vector<parameters> parameters; std::vector<stmtptr> body;` | Оголошення функції; `id` призначається через GOR |
| `program` | `std::vector<stmtptr> statements;` | Кореневий контейнер, що повертається `parser::mainparse()` |

## 5. Публічний API та інтерфейси

Підключіть `ast/ast.hxx`, щоб отримати обидва файли `exprs.hxx` і `stmts.hxx`.

## 6. Приклади та сценарії використання

Для `int x = 1 + 2;` метод `parser::mainparse()` повертає:
- `program.statements[0]` → `varDeclStmt { id=<GOR id>, name="x", type={INTEGERTYPE, 0, false}, initializer=BinaryExpr(LiteralExpr(1), PLUS, LiteralExpr(2)), isconst=false, isHeapAllocated=false }`.

## 7. Обмеження

- **Немає прямих позицій коду на вузлах виразів/інструкцій**, окрім токенів та ID у GOR на оголошеннях.
- **Немає інтерфейсу Visitor:** Споживачі покладаються на ланцюжки `dynamic_cast`.
- **Відсутній явний `#include <vector>`** у `exprs.hxx` і `stmts.hxx` (приходить транзитивно з `lexer/lexer.hxx`).
- **Застарілий коментар файлу:** рядок 2 у `exprs.hxx` вказує `compiler/parser/ast.hxx`.
- **Непослідовне іменування:** змішуються `PascalCase`, `camelCase` та нижній регістр (`Blockstmt`, `Ifstmt`, `varDeclStmt`, `expressionstmt`, `returnstmt`, `fnstmt`).
- **Невикористане поле:** `VariableExpr::target` ніде в репозиторії не читається і не записується.

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [Парсер](parser.md) · [Глобальний реєстр об’єктів](../global-object-register/index.md) · [Семантичний аналізатор](../semantic/analyzer.md)
