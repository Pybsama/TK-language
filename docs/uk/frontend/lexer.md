# Лексер

**Мова:** Українська | [English](../../en/frontend/lexer.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/lexer/`  
**Ціль CMake:** `tkc_frontend` (`compiler/tkc_frontend/CMakeLists.txt`)  
**Збірний заголовок:** `include/lexer.hxx`

Лексер виконує однопрохідне посимвольне сканування рядка `std::string` і повертає `std::vector<token>`, що закінчується `tokenType::eof`.

## 2. Призначення та відповідальності

- Класифікувати ключові слова, ідентифікатори, цілочислові та дробові літерали, рядкові та символьні літерали, оператори й розділові знаки.
- Пропускати пробільні символи ASCII та однорядкові коментарі `//`.
- Відстежувати `line`, `column` і `filename` для переведень рядків `\r`, `\n` і `\r\n`.
- Видавати токени `tokenType::invalid` для нерозпізнаних символів або некоректних літералів замість викидання винятків.

## 3. Архітектура

Реалізація розділена між трьома одиницями трансляції:

| Файл | Відповідальність |
|---|---|
| `tokens.hxx` | Визначає `enum class tokenType` (54 значення) |
| `lexer.hxx` | Визначає `struct token` (із `SourceLocation`) та `class lexer` |
| `src/lexer.cxx` | Головний цикл (`mainlexer`, `getFileLexer`), помічники курсора та позиції (`advance`, `peek`, `match`, `currentLocation`), пробіли/коментарі, `readNumber`, `readstr`, `readchar` |
| `src/read_identifiers.cxx` | `readIdentifier()` і ланцюжок перевірки ключових слів (21 ключове слово) |
| `src/read_operators.cxx` | `readOperator(char)` для 1- і 2-символьних операторів та пунктуації |

```mermaid
flowchart TD
    START["mainlexer(source, source_name)"] --> LOOP{"current < src.size()"}
    LOOP -- "//" --> CMT["skipcomment()"] --> LOOP
    LOOP -- "isspace" --> WS["advance() + skipWhitespace()"] --> LOOP
    LOOP -- "isalpha або '_'" --> ID["readIdentifier()"] --> ADD["addToken()"] --> LOOP
    LOOP -- "isdigit" --> NUM["readNumber()"] --> ADD
    LOOP -- "'\"'" --> STR["readstr()"] --> ADD
    LOOP -- "'\\''" --> CHR["readchar()"] --> ADD
    LOOP -- Інше --> OP["readOperator()"] --> ADD
    LOOP -- Кінець --> EOF["addToken(eof, \"\")"]
```

## 4. Внутрішня реалізація

### 4.1 Ключові слова (`read_identifiers.cxx`)

Символи ідентифікатора задовольняють `std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_'`, а початковий символ — `std::isalpha(...) || peek() == '_'`.

| Лексема | `tokenType` | Лексема | `tokenType` | Лексема | `tokenType` |
|---|---|---|---|---|---|
| `if` | `IF` | `int` | `INTEGERTYPE` | `false` | `FALSE` |
| `for` | `FOR` | `const` | `Const` | `use` | `USE` |
| `else` | `ELSE` | `char` | `CHARTYPE` | `inc` | `INC` |
| `nullptr` | `NULLPTR` | `float` | `FLOATTYPE` | `ptr` | `ptr` |
| `while` | `WHILE` | `return` | `Return` | `new` | `New` |
| `bool` | `BOOLTYPE` | `fn` | `FNTYPE` | `delete` | `Delete` |
| `void` | `VOIDTYPE` | `true` | `TRUE` | `mut` | `mut` |

Будь-який інший ідентифікатор отримує `tokenType::IDENTIFIER`. Зауважте, що `mut` токенізується тут, але не обробляється у `parser` або `semantic`.

### 4.2 Числові літерали (`readNumber`)

- Зчитує одну або більше цифр ASCII.
- Зчитує дробову частину **лише тоді**, коли після `.` одразу йде цифра ASCII (`isdigit(src[current + 1])`), повертаючи `FLOAT_LITERAL`; інакше повертає `INTEGER_LITERAL` і залишає `.` для наступної ітерації (де `readOperator` видає `invalid`).
- Шістнадцяткові, двійкові, вісімкові літерали, суфікси (`f`/`u`) та наукова нотація (`1e5`) не підтримуються.

### 4.3 Рядкові літерали (`readstr`)

- Споживає відкриваючі `"`.
- Зупиняється з `tokenType::invalid` на `\n` або EOF до закриваючих `"`.
- Обробляє `\` через прапорець `escaped`, щоб наступний символ пропускався (підтримує `\"` і `\\` без передчасного завершення рядка).

### 4.4 Символьні літерали (`readchar`)

- Споживає відкриваючі `'`.
- Встановлює `valid = false` на EOF, `\n` або негайних `'` (порожнє `''`).
- Для `\` приймає лише `\n`, `\t`, `\r`, `\0`, `\'` або `\\`; інші escape-літери встановлюють `valid = false`.
- Викликає `match('\'')` для закриваючих лапок. Якщо відсутні — ставить `valid = false` і споживає символи до `\n`, `'` або EOF.
- Повертає `CHAR_LITERAL`, якщо `valid`, інакше `invalid`.

### 4.5 Оператори та розділові знаки (`read_operators.cxx`)

| Вхід | Токен | Вхід | Токен |
|---|---|---|---|
| `=` / `==` | `ASSIGN` / `EQUAL` | `<` / `<=` | `LESS` / `LESSEQUAL` |
| `+` / `+=` | `PLUS` / `PLUSASSIGN` | `>` / `>=` | `GREATER` / `GREATEREQUAL` |
| `-` / `-=` | `MINUS` / `MINUSASSIGN` | `&&` / `&` | `AND` / `ref` |
| `*` / `*=` | `MULTIPLY` / `MULTIPLYASSIGN` | `\|\|` / `\|` | `OR` / `invalid` |
| `/` / `/=` | `DIVIDE` / `DIVIDEASSIGN` | `::` / `:` | `scope` / `invalid` |
| `!` / `!=` | `NOT` / `NOTEQUAL` | `;` `,` `(` `)` `{` `}` | `semicolon`, `comma`, `leftparen`, `rightparen`, `leftbrace`, `rightbrace` |

Усі інші одиничні символи повертають `tokenType::invalid`.

### 4.6 Перевірені дефекти в `lexer`

1. **Дубльоване оголошення поля:** `lexer.hxx` оголошує `std::string src;` **двічі** всередині `class lexer` (помилка компіляції).
2. **Перевернуте присвоєння в `mainlexer()`:** Написано `source_name = filename;` замість `filename = std::move(source_name);`, тому `this->filename` залишається порожнім.
3. **Застаріле `tokenLocation`:** `tokenLocation = currentLocation();` обчислюється **один раз** до циклу сканування замість перед кожним токеном, тому всі токени отримують початкову позицію (рядок 1, колонка 1).
4. **Відсутність скидання рядка/колонки при повторному використанні:** `mainlexer()` скидає `source_location` у `(1, 1)`, але **не** скидає `this->line`, `this->column` і `this->previous_was_CR`.
5. **Розбіжність сигнатури у викликачів:** `SourceLoader::expandFile()` і `lexer/tests/test_lexer.cxx` досі викликають `mainlexer(source)` з 1 аргументом замість 2.

## 5. Публічний API та інтерфейси

| Символ | Файл | Опис |
|---|---|---|
| `enum class tokenType` | `tokens.hxx` | Перелік типів токенів (змішаний стиль іменування: `IF`, `Const`, `Return`, `New`, `Delete`, `ptr`, `mut`, `ref`, `semicolon`, `eof`) |
| `struct token` | `lexer.hxx` | `{ tokenType TokenType; std::string lexeme; SourceLocation location; }` |
| `lexer::mainlexer` | `lexer.hxx` | `std::vector<token> mainlexer(const std::string& source, std::string source_name)` |
| `lexer::getFileLexer` | `lexer.hxx` | Читає файл через `file::readFile`, потім викликає `mainlexer(source, path)` |

## 6. Приклади та сценарії використання

```cpp
lexer scanner;
auto tokens = scanner.mainlexer("fn int main() { return 0; }", "example.tk");
```

Див. `compiler/tkc_frontend/lexer/tests/test_lexer.cxx`, де міститься 14 тест-кейсів для ключових слів, ідентифікаторів, чисел, операторів, рядків, символів, коментарів, некоректних токенів, порожнього входу та повторного використання лексера.

## 7. Обмеження

- **Дубль `std::string src;`** у `lexer.hxx` блокує компіляцію.
- **Дефекти `SourceLocation` на токенах** (перевернуте присвоєння, фіксація один раз до циклу, відсутність скидання при повторному використанні).
- **Немає блокових коментарів (`/* ... */`).**
- **Немає ключового слова типу `string`, `%`, `++`/`--`, побітових операторів, дужок `[]` і крапки `.`.**
- **Зайве підключення:** `lexer.hxx` підключає `tkc_global_object_register/global_object_register.hxx`, хоча `lexer` не використовує GOR.
- **Немає валідації escape-послідовностей у `readstr()`.**

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [SourceLoader](source-loader.md) · [Парсер](parser.md) · [Граматика та синтаксис](../language/grammar-and-syntax.md) · [Тестування](../development/testing.md) · [Перевірені проблеми](../development/verified-issues.md)
