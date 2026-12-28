# Глобальний реєстр об’єктів (GOR)

**Мова:** Українська | [English](../../en/global-object-register/index.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_global_object_register/{types.hxx, global_object_register.hxx, src/global_symbol_table.cxx}`  
**Ціль CMake:** `tkc_gst` (`compiler/tkc_global_object_register/CMakeLists.txt`)  
**Збірний заголовок:** `include/gor.hxx`

**Глобальний реєстр об’єктів (GOR — Global Object Register)** — у коментарях і реалізації також згадується під старою назвою *Global Symbol Table (GST)* — це загальнокомпіляторний реєстр, який зіставляє випадкові 64-бітні ідентифікатори `gor::ObjectID` із легкими записами об’єктів (тип `types` + `SourceLocation`).

## 2. Призначення та відповідальності

- Призначати унікальні ідентифікатори `gor::ObjectID` (`uint64_t`) оголошеним сутностям AST (`fnstmt`, `parameters`, `varDeclStmt`).
- Зберігати вид кожного зареєстрованого об’єкта (`types`) та його `SourceLocation` для подальших підсистем, зокрема `tkc_diagnostics`.
- Надавати допоміжні методи пошуку (`get_location`, `find_object`, `get_object`).

## 3. Архітектура

- Залежить від `compiler/tkc_frontend/common/sourcepos.hxx` (`SourceLocation`).
- Підключається у:
  - `compiler/tkc_frontend/ast/stmts.hxx` (через `gor.hxx`)
  - `compiler/tkc_frontend/lexer/lexer.hxx` (пряме підключення заголовка)
  - `compiler/tkc_frontend/parser/src/statements.cxx` та `src/memory.cxx` (викликає `global_object_register.add_object(...)`)
  - `compiler/tkc_diagnostics/diagnostics_definitions.hxx` (через `gor.hxx`, вбудовує `object` у `diagnostic_info`)

## 4. Внутрішня реалізація

### 4.1 Види об’єктів (`types.hxx`)

```cpp
enum class types {
    Variable,
    Function,
    Parameter,
    methos, // друкарська помилка у коді замість "method"
    field
};
```

### 4.2 Оголошення реєстру (`global_object_register.hxx`)

```cpp
namespace gor {
    using ObjectID = uint64_t;
};

struct object {
    types type;
    SourceLocation location;
};

class GOR {
private:
    std::map<gor::ObjectID, object> objects;

public:
    std::optional<SourceLocation> get_location(gor::ObjectID id) const;
    gor::ObjectID add_object(object obj);
    bool find_object(gor::ObjectID id);
    const std::optional<object> get_object(gor::ObjectID id);
};

using gor_make = GOR;
gor_make global_object_register;
```

### 4.3 Генерація ID та пошук (`src/global_symbol_table.cxx`)

Використовує статичні `std::random_device` і `std::mt19937_64` для генерації випадкових 64-бітних ID та зберігає записи в `std::map<gor::ObjectID, object>`.

### 4.4 Перевірені дефекти компіляції та логіки

1. **Невідповідність імен між заголовком і реалізацією:** `src/global_symbol_table.cxx` визначає методи зі старими іменами `gst::ObjectID` і `global_symbol_table_methods::` замість `gor::ObjectID` і `GOR::`. Через це `tkc_gst` не може скомпілюватися із `global_object_register.hxx`.
2. **Не-`inline` глобальна змінна в заголовку:** `gor_make global_object_register;` у `global_object_register.hxx` не має `inline` або `extern`, що призводить до помилок повторного визначення під час лінкування (порушення ODR) при підключенні у кількох одиницях трансляції.
3. **Нескінченний цикл при колізії ID:** в `add_object()` цикл `while (find != objects.end()) { id = generate_id(); }` ніколи не оновлює ітератор `find`.
4. **Друкарська помилка в enum:** `types::methos` замість `method`.
5. **Недетерміновані випадкові ID:** генеруються через `std::random_device` / `std::mt19937_64`, тому змінюються між запусками.
6. **Незначні недоліки API:** `find_object` і `get_object` не є `const`; `get_object` повертає `const std::optional<object>` за значенням; змінна `auto it = objects.emplace(...)` не використовується.
7. **Неузгодженість шляхів `#include`:** `global_object_register.hxx` підключає `"tkc_frontend/common/sourcepos.hxx"` (вимагає `compiler/` у шляхах пошуку), тоді як `src/global_symbol_table.cxx` підключає `"tkc_global_object_register/..."`.

## 5. Публічний API та інтерфейси

| Символ | Файл | Опис |
|---|---|---|
| `enum class types` | `types.hxx` | `Variable`, `Function`, `Parameter`, `methos`, `field` |
| `gor::ObjectID` | `global_object_register.hxx` | `using ObjectID = uint64_t;` |
| `struct object` | `global_object_register.hxx` | `{ types type; SourceLocation location; }` |
| `class GOR` | `global_object_register.hxx` | `get_location`, `add_object`, `find_object`, `get_object` |
| `gor_make` | `global_object_register.hxx` | Псевдонім для `GOR` |
| `global_object_register` | `global_object_register.hxx` | Глобальний екземпляр реєстру *(ризик ODR через відсутність `inline`)* |

## 6. Приклади та сценарії використання

Як викликається з `parser/src/statements.cxx` та `parser/src/memory.cxx`:

```cpp
function->id = global_object_register.add_object({types::Function, name.location});
varDecl->id  = global_object_register.add_object({types::Variable, name.location});
```

## 7. Обмеження

- **Не компілюється у поточному вигляді** через розбіжність `gst::ObjectID` / `global_symbol_table_methods::` у `src/global_symbol_table.cxx`.
- **Порушення ODR** через не-`inline` визначення `global_object_register` у заголовку.
- **Відсутні API видалення/очищення** та потокобезпека.
- **Відсутні модульні тести** для GOR у репозиторії.

---

**Пов’язані матеріали:** [Індекс документації](../index.md) · [AST](../frontend/ast.md) · [Парсер](../frontend/parser.md) · [Рушій діагностики](../diagnostics/diagnostics-engine.md) · [Перевірені проблеми](../development/verified-issues.md)
