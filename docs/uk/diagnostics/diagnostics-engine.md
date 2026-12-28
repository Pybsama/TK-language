# Рушій діагностики

**Мова:** Українська | [English](../../en/diagnostics/diagnostics-engine.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_diagnostics/{diagnostic_types.hxx, diagnostics_definitions.hxx, src/diagnostic_code_generator.cxx, src/throw_diagnostic.cxx}`  
**Ціль CMake:** `tkc_diagnostic`  
**Збірний заголовок:** `include/diagnostic.hxx`

Цей компонент визначає типи метаданих діагностики компілятора, генерує випадкові 6-символьні буквено-цифрові коди помилок і забезпечує базовий вивід у консоль через `diagnostics::throw_diagnostic`.

## 2. Призначення та відповідальності

- Перелічувати підсистеми компілятора та рівні серйозності.
- Об’єднувати `(subsystem, level, object)` у `diagnostic_info` (із використанням `gor::object` із `gor.hxx`).
- Генерувати коди діагностики зі спробою унікальності з алфавіту `[0-9A-Z]`.
- Форматувати та виводити повідомлення діагностики у `std::cout`.

## 3. Архітектура

`tkc_diagnostics` залежить від `compiler/tkc_frontend/common/sourcepos.hxx` (`SourceLocation`) та `include/gor.hxx` (`object`). Жодна інша підсистема компілятора наразі не викликає `tkc_diagnostics`.

## 4. Внутрішня реалізація

### 4.1 Таксономія (`diagnostic_types.hxx`)

```cpp
enum class subsystem {
    lexer,
    parser,
    semantic,
    safetifier,
    limits, // запланована можливість
    source_loader,
    linker,
    none // для внутрішніх помилок
};

enum class level {
    error,
    warning,
    help,
    internal,
    fatal
};
```

*(Примітка: `ir` / `middleend` і `sair` не входять до `enum class subsystem`; `limits` і `linker` є запланованими компонентами.)*

### 4.2 Типи даних (`diagnostics_definitions.hxx`)

```cpp
class diagnostic_code_gen {
public:
    static std::string generate_code();
};

static std::vector<std::string> diagnostic_codes;

struct diagnostic_info {
    subsystem subsystem;
    level level;
    object object;
};

using diagnostic = diagnostic_info;
static diagnostic_code_gen diagcode;

struct diagnostics {
    void throw_diagnostic(diagnostic diagnostic, std::string mess);
};
```

### 4.3 Генератор кодів (`src/diagnostic_code_generator.cxx`)

Генерує 6-символьний рядок із `0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ` за допомогою статичних `std::random_device` і `std::mt19937`, перевіряючи унікальність за `diagnostic_codes`.

### 4.4 Форматувальник виводу (`src/throw_diagnostic.cxx`)

Перетворює `Diagnostic.level` і `Diagnostic.subsystem` у читабельні рядки, генерує `error_code` через `diagcode.generate_code()` і друкує:

```cpp
std::cout << '[' << Subsystem << ']: '
          << Level << ": " << mess << '\n';

if (Level != "Internal") {
    std::cout << "Line: " << Diagnostic.object.location.getLine() << '\n';
    std::cout << "Column: " << Diagnostic.object.location.getColumn() << '\n';
    std::cout << "Error code: " << error_code << '\n';
}
```

### 4.5 Перевірені дефекти

1. **Помилка багатосимвольного літералу у `src/throw_diagnostic.cxx`:** `': '` є багатосимвольним літералом типу `int`, а не рядковим літералом `": "`, тому `std::cout` друкує ціле число замість `: `.
2. **Відсутній `return` при колізії в `diagnostic_code_gen::generate_code()`:**
   ```cpp
   if (find == diagnostic_codes.end()) {
       diagnostic_codes.push_back(code);
   } else {
       diagnostic_code_gen::generate_code(); // значення повернення відкидається!
   }
   return code; // натомість повертається код із колізією!
   ```
3. **`static`-змінні у заголовку:** `static std::vector<std::string> diagnostic_codes;` і `static diagnostic_code_gen diagcode;` створюють окремі копії в кожній одиниці трансляції, яка підключає `diagnostics_definitions.hxx`, порушуючи унікальність кодів між TU.
4. **Недетерміновані випадкові коди:** Генеруються через `std::random_device` / `std::mt19937`, тому коди неможливо відтворити між запусками чи задокументувати як стабільні ID (наприклад, `E0001`).
5. **Незначна примітка:** `code.reserve(12)` резервує 12 байт, хоча генерується лише 6 символів, а `chars.size() - 1` спричиняє попередження `-Wconversion`.

## 5. Публічний API та інтерфейси

- `enum class subsystem`
- `enum class level`
- `class diagnostic_code_gen` (`static std::string generate_code()`)
- `struct diagnostic_info` / `using diagnostic = diagnostic_info;`
- `struct diagnostics` (`void throw_diagnostic(diagnostic diagnostic, std::string mess)`)

## 6. Приклади та сценарії використання

```cpp
diagnostics diag;
diag.throw_diagnostic(
    {subsystem::parser, level::error, {types::Variable, loc}},
    "Unexpected token"
);
```

*(Примітка: наразі вивід друкує ціле число замість `": "` через літерал `': '`.)*

## 7. Обмеження

- **Помилка багатосимвольного літералу** (`': '`) у `throw_diagnostic.cxx`.
- **Помилка колізії** в `diagnostic_code_gen::generate_code()`.
- **Локальний для TU `static`-вектор** у заголовку замість єдиного спільного сховища.
- **Немає виводу у `stderr`, фрагментів коду, підказок виправлення чи кодів завершення.**
- **Немає інтеграції** з фронтендом, семантикою, IR або Safetifier.

---

**Пов’язані матеріали:** [Індекс діагностики](index.md) · [Глобальний реєстр об’єктів](../global-object-register/index.md) · [Спільна інфраструктура](../frontend/common-and-source-location.md) · [Перевірені проблеми](../development/verified-issues.md)
