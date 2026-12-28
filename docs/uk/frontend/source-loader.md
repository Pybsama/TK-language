# SourceLoader

**Мова:** Українська | [English](../../en/frontend/source-loader.md)

---

## 1. Вступ

**Розташування:** `compiler/tkc_frontend/common/source/source_loader.{hxx,cxx}`  
**Ціль CMake:** `tkc_frontend` (`compiler/tkc_frontend/CMakeLists.txt`)  
**Збірний заголовок:** `include/source.hxx`

`SourceLoader` читає вхідний файл TK, токенізує його за допомогою `lexer`, рекурсивно розгортає директиви `inc` і `use` у єдиний плоский потік токенів, виявляє циклічні залежності, обмежує глибину включення значенням `256` і дедуплікує імпорти стандартної бібліотеки `use`.

## 2. Призначення та відповідальності

- Відокремити завантаження файлів і розгортання директив від `parser`.
- Гарантувати, що `parser` отримує потік токенів без директив, завершений рівно одним `tokenType::eof`.
- Розв’язувати відносні шляхи `inc` відносно батьківського каталогу **файлу, який містить директиву**.
- Розв’язувати директиви `use tklib::<module>;` відносно кореневого каталогу стандартної бібліотеки платформи.

## 3. Архітектура

```mermaid
flowchart TD
    LOAD["load(entryFile)"] --> EXP["expandFile(path, includeStack, importedModules, output)"]
    EXP --> DEPTH{"includeStack.size() >= 256?"}
    DEPTH -- Так --> ERR1["throw runtime_error"]
    DEPTH -- Ні --> NORM["normalizePath(path)"]
    NORM --> CYC{"у includeStack?"}
    CYC -- Так --> ERR2["throw runtime_error (циклічна залежність)"]
    CYC -- Ні --> PUSH["push_back(absolutePath)"]
    PUSH --> READ["file::readFile() + lexer::mainlexer()"]
    READ --> LOOP{"Для кожного токена != eof"}
    LOOP -- INC --> INC["decodeStringLiteral() + ';'\nвідносно parent_path\nexpandFile() (БЕЗ дедуплікації)"]
    LOOP -- USE --> USE["resolveStandardLibrary() + ';'\nnormalizePath()\nякщо не в importedModules:\n  expandFile(), потім insert"]
    LOOP -- Інше --> OUT["output.push_back(token)"]
    INC --> LOOP
    USE --> LOOP
    OUT --> LOOP
    LOOP -- Готово --> POP["pop_back(includeStack)"]
    POP --> EOF["додати єдиний tokenType::eof (у load())"]
```

## 4. Внутрішня реалізація

### 4.1 Нормалізація шляхів (`normalizePath`)

```cpp
std::filesystem::weakly_canonical(std::filesystem::absolute(path))
```

Використання `weakly_canonical` забезпечує нормалізацію символьних посилань і сегментів `..` для виявлення циклів і дедуплікації навіть тоді, коли цільовий файл ще не існує (дозволяючи `file::readFile` викинути помилку відкриття).

### 4.2 Декодування рядкового літералу (`decodeStringLiteral`)

- Вимагає `literal.size() >= 2`, з початковими та кінцевими `'"'`.
- Розекрановує лише `\"` та `\\` усередині тіла літералу; інші послідовності зі зворотним слешем копіюються без змін.
- Викидає `std::runtime_error("Include path cannot be empty")`, якщо декодований результат порожній.

### 4.3 Кореневий каталог стандартної бібліотеки (`standardLibraryRoot`)

- **Windows (`#ifdef _WIN32`):** повертає `Path(R"(C:\.TKlang\tklib\stdlib)")` (сирий рядковий літерал).
- **Інші ОС (`#else`):** читає `std::getenv("HOME")`. Якщо `nullptr` або порожній — викидає `std::runtime_error("Cannot resolve HOME environment variable")`. Інакше повертає `Path(home) / ".TKlang" / "tklib" / "stdlib"`.

### 4.4 Алгоритм розв’язання `use` (`resolveStandardLibrary`)

1. Очікує `tokens[index].TokenType == tokenType::IDENTIFIER`.
2. У циклі, поки `tokens[index].TokenType == tokenType::scope` (`::`), споживає `::` та наступний `IDENTIFIER`.
3. Вимагає `components.size() == 2 && components[0] == "tklib"`.
4. Повертає `standardLibraryRoot() / (components[1] + ".tk")`.

*(Примітка: додається лише `.tk`, ніколи `.tkl`, а вкладені простори імен на кшталт `tklib::a::b` відхиляються.)*

### 4.5 Виявлення циклів, ліміт глибини та безпека винятків

- Директиви `inc` **ніколи** не дедуплікуються: подвійне включення одного й того самого файлу розгортає його токени двічі (перевіряється у `common/tests/test_source_loader.cxx`).
- Директиви `use` додаються в `importedModules` **лише після** успішного завершення `expandFile`, щоб невдалий імпорт не зіпсував стан у разі перехоплення винятку.
- Внутрішні токени `eof` відкидаються; `load()` додає рівно один `{tokenType::eof, ""}` у кінці.
- **Складність:** Для глибини включення $d$ і кількості токенів $T$ перевірка циклів через `std::find` у `includeStack` коштує $O(d)$ на кожне включення (обмежено $d \le 256$), а пошук в `importedModules` — $O(1)$ у середньому через `std::unordered_set<Path>`.

### 4.6 Перевірена розбіжність компіляції

`expandFile()` викликає `tokenizer.mainlexer(source)` з **одним аргументом**, тоді як `lexer::mainlexer` у `lexer.hxx` тепер вимагає **два аргументи**: `(const std::string& source, std::string source_name)`.

## 5. Публічний API та інтерфейси

| Символ | Видимість | Сигнатура |
|---|---|---|
| `SourceLoader::MAX_INCLUDE_DEPTH` | Private | `static constexpr size_t MAX_INCLUDE_DEPTH = 256` |
| `SourceLoader::load` | Public | `std::vector<token> load(const Path& entryFile)` |

## 6. Приклади та сценарії використання

```cpp
SourceLoader loader;
std::vector<token> stream = loader.load("compiler/tkc_frontend/common/tests/fixtures/source_loader/main.tk");
```

Підтримуваний синтаксис директив:
- `inc "parts/one.tk";`
- `inc "sub/file.tkl";`
- `use tklib::ios;`

## 7. Обмеження

- **Застарілий виклик `mainlexer`:** Викликає `tokenizer.mainlexer(source)` без передачі `absolutePath.string()` другим аргументом.
- **Фіксований двокомпонентний шлях `use`:** Приймається лише `tklib::<name>`, що розв’язується в `<root>/<name>.tk`; файли `.tkl` стандартної бібліотеки та глибші простори імен не підтримуються.
- **Розбіжність у коментарі:** Коментар у коді згадує `binaries/ios.tk`, але реалізація додає `<name>.tk` безпосередньо в `stdlib`.
- **Немає дедуплікації `inc` або include-guard механізму.**
- **Помилка шляху у CMake:** `compiler/tkc_frontend/CMakeLists.txt` вказує `source/source_loader.cxx` замість `common/source/source_loader.cxx`.

---

**Пов’язані матеріали:** [Індекс фронтенду](index.md) · [Спільна інфраструктура](common-and-source-location.md) · [Лексер](lexer.md) · [Тестування](../development/testing.md) · [Перевірені проблеми](../development/verified-issues.md)
