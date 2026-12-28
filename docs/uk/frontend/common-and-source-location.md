# Спільна інфраструктура та позиція у вихідному коді

**Мова:** Українська | [English](../../en/frontend/common-and-source-location.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/common/`

Каталог `common` забезпечує читання файлів (`file`), спільне відстеження позицій у сирцевому коді (`SourceLocation`), `SourceLoader` (описано окремо в [SourceLoader](source-loader.md)) і набір тестів `source_loader_test` у `common/tests/`.

## 2. Призначення та відповідальності

- **`file`** перевіряє розширення вихідного файлу (`.tk` або `.tkl`), відкриває його в двійковому режимі, зчитує весь вміст у `std::string` і записує ім’я файлу в глобальний `source_location`.
- **`SourceLocation`** моделює значення позиції `(filename, line, column)`, яке використовується в `file`, `lexer`, `token`, `gor::object` і `tkc_diagnostics`.

## 3. Архітектура

- `file` залежить від `common/sourcepos.hxx`.
- `lexer` залежить від `file/file.hxx` і `common/sourcepos.hxx`.
- `tkc_global_object_register` залежить від `common/sourcepos.hxx`.
- `tkc_diagnostics` залежить від `gor.hxx` і `common/sourcepos.hxx`.

## 4. Внутрішня реалізація

### 4.1 `file::readFile(const std::string& path)` (`common/file/file.cxx`)

Кроки виконання:
1. Викликає `source_location.setFilename(path)` **до** перевірки розширення або відкриття файлу.
2. Витягує `std::filesystem::path(path).extension().string()`.
3. Відхиляє будь-яке розширення, крім `.tk` або `.tkl`, викидаючи `std::runtime_error("Invalid file extension: " + extension + ". Expected .tk or .tkl")`.
4. Відкриває `std::ifstream input(path, std::ios::binary)`. Якщо `!input.is_open()`, викидає `std::runtime_error("Cannot open file: " + path)`.
5. Копіює `input.rdbuf()` у `std::stringstream`.
6. Перевіряє `input.bad()` і викидає `std::runtime_error("Failed to read file: " + path)` у разі помилки вводу/виводу.
7. Повертає `buffer.str()`.

**Примітка:** Завдяки двійковому режиму переведення рядків CRLF (`\r\n`) зберігаються без змін; `lexer::advance()` явно відстежує `\r`, `\n` і `\r\n`.

### 4.2 `SourceLocation` і `source_location` (`common/sourcepos.hxx`)

```cpp
class SourceLocation {
private:
    std::string filename;
    uint32_t line;
    uint32_t column;

public:
    SourceLocation() = default;

    void addColumn() { ++column; }
    void addLine() { ++line; }
    void setFilename(const std::string& value) { filename = value; }
    void setLine(uint32_t value) { line = value; }
    void setColumn(uint32_t value) { column = value; }
    const std::string& getFilename() const { return filename; }
    uint32_t getLine() const { return line; }
    uint32_t getColumn() const { return column; }
};

inline SourceLocation source_location;
```

`SourceLocation` підтримує конструювання за замовчуванням і копіювання, тому може зберігатися за значенням у `token` і `gor::object`.

**Примітка:** Поля `line` і `column` не мають ініціалізаторів за замовчуванням (`= 1` або `= 0`), тому створені за замовчуванням об’єкти `SourceLocation` мають невизначені значення до явного виклику `setLine()` / `setColumn()`. Крім того, `source_location` є глобальним змінним станом — вкладений лексинг у `SourceLoader::expandFile` перезаписує його.

## 5. Публічний API та інтерфейси

| Символ | Файл | Сигнатура |
|---|---|---|
| `file::readFile` | `common/file/file.hxx` | `std::string readFile(const std::string& path)` |
| `SourceLocation::SourceLocation` | `common/sourcepos.hxx` | `SourceLocation() = default` |
| `SourceLocation::addColumn` | `common/sourcepos.hxx` | `void addColumn()` |
| `SourceLocation::addLine` | `common/sourcepos.hxx` | `void addLine()` |
| `SourceLocation::setFilename` | `common/sourcepos.hxx` | `void setFilename(const std::string& value)` |
| `SourceLocation::setLine` | `common/sourcepos.hxx` | `void setLine(uint32_t value)` |
| `SourceLocation::setColumn` | `common/sourcepos.hxx` | `void setColumn(uint32_t value)` |
| `SourceLocation::getFilename` | `common/sourcepos.hxx` | `const std::string& getFilename() const` |
| `SourceLocation::getLine` | `common/sourcepos.hxx` | `uint32_t getLine() const` |
| `SourceLocation::getColumn` | `common/sourcepos.hxx` | `uint32_t getColumn() const` |
| `source_location` | `common/sourcepos.hxx` | `inline SourceLocation source_location;` |

## 6. Приклади та сценарії використання

```cpp
file reader;
std::string content = reader.readFile("program.tk");
```

Зверніть увагу, що `file::readFile` не приймає розширення `.tk` в іншому регістрі (наприклад, `.TK`), оскільки порівняння рядків є точним.

## 7. Обмеження

- **Неініціалізовані `line` та `column`:** Об’єкти `SourceLocation`, створені за замовчуванням, залишають обидва поля `uint32_t` невизначеними.
- **Глобальний змінний `source_location`:** `SourceLoader` і `lexer` змінюють глобальний екземпляр без збереження/відновлення позиції батьківського файлу.
- **Неповна перевірка помилок читання:** Перевіряється лише `input.bad()` (не `fail()`).
- **Помилка шляху у CMake:** `compiler/tkc_frontend/CMakeLists.txt` вказує `file/file.cxx` замість `common/file/file.cxx`.

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [SourceLoader](source-loader.md) · [Лексер](lexer.md) · [Глобальний реєстр об’єктів](../global-object-register/index.md) · [Рушій діагностики](../diagnostics/diagnostics-engine.md) · [Перевірені проблеми](../development/verified-issues.md)
