# Система збирання

**Мова:** Українська | [English](../../en/development/build-system.md)

---

## 1. Вступ

**Розташування:** `CMakeLists.txt`, `cmake/compiler_options.cmake`, компонентні файли `CMakeLists.txt` і `eco.toml`

TK Language використовує **CMake >= 3.20** зі стандартом **C++20** (`CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`).

## 2. Призначення та відповідальності

Координувати модульні цілі статичних бібліотек між підсистемами компілятора, надавати шляхи пошуку заголовків через `target_include_directories` і реєструвати модульні тести CTest, коли увімкнено `BUILD_TESTING`.

## 3. Архітектура

### 3.1 Фактична карта цілей CMake

| Ціль | Тип | `CMakeLists.txt` | Вихідні файли | Залежності (`target_link_libraries`) |
|---|---|---|---|---|
| `tkc_frontend` | `STATIC` | `compiler/tkc_frontend/CMakeLists.txt` | `source/source_loader.cxx` *(застарілий!)*, `file/file.cxx` *(застарілий!)*, `lexer/src/{lexer,read_identifiers,read_operators}.cxx`, `parser/src/{memory,expressions,statements}.cxx` | — |
| `tkc_gst` | `STATIC` | `compiler/tkc_global_object_register/CMakeLists.txt` | `src/global_symbol_table.cxx` | — |
| `tkc_ir` | `STATIC` | `compiler/tkc_ir_middleend/CMakeLists.txt` | `ir/ir.cxx`, `ir/alloc_free.cxx` | `tkc_includes` *(не визначено!)* |
| `tkc_semantic` | `STATIC` | `compiler/tkc_static_analysis/semantic/CMakeLists.txt` | `analyzer/{analyzer,statements,expressions,variables}.cxx`, `type/type.cxx`, `symbol/symbol.cxx`, `symboltable/smb.cxx` | `tkc_includes` *(не визначено!)* |
| `tkc_safetifier` | `STATIC` | `compiler/tkc_static_analysis/safetifier/CMakeLists.txt` | `cfg/analysis/cfg.cxx`, `cfg/analysis/dataflow/{dataflow,dataflowstate,transfer_functions}.cxx`, `cfg/analysis/dataflow/solver/solver.cxx`, `sair/analyses/uaf/uaf.cxx` | — |
| `tkc_sftr_state` | `STATIC` | `compiler/tkc_static_analysis/safetifier/state/CMakeLists.txt` | `src/allocation.cxx`, `src/memory_state_merging.cpp`, `src/pointer.cpp` | `tkc_includes` *(не визначено!)* |
| `tkc_diagnostic` | `STATIC` | `compiler/tkc_diagnostics/CMakeLists.txt` | `src/diagnostic_code_generator.cxx`, `src/throw_diagnostic.cxx` | — |
| `source_loader_test` | `EXECUTABLE` | `compiler/tkc_frontend/CMakeLists.txt` (під `BUILD_TESTING`) | `common/source/tests/test_source_loader.cxx` *(застарілий!)* | `tkc_frontend` |
| `parser_test` | `EXECUTABLE` | `compiler/tkc_frontend/CMakeLists.txt` (під `BUILD_TESTING`) | `parser/tests/test_parser.cxx` | `tkc_parser` *(не визначено!)* |
| `lexer_test` | `EXECUTABLE` | `compiler/tkc_frontend/CMakeLists.txt` (під `BUILD_TESTING`) | `lexer/tests/test_lexer.cxx` | `tkc_frontend` |

## 4. Внутрішня реалізація

### 4.1 Перевірені дефекти CMake

1. **Подвійний `add_subdirectory(compiler/tkc_frontend)`** у кореневому `CMakeLists.txt` (викликається і в рядку 11, і в рядку 15).
2. **Невизначена ціль `tkc` у кореневому `CMakeLists.txt`:** рядок 22 викликає `target_include_directories(tkc INTERFACE ...)` без попереднього `add_library(tkc INTERFACE)`.
3. **Невизначена ціль `tkc_includes`:** `tkc_ir`, `tkc_semantic` і `tkc_sftr_state` досі лінкують `tkc_includes`, яку прибрали з кореневого `CMakeLists.txt`.
4. **Застарілі шляхи вихідних файлів у `compiler/tkc_frontend/CMakeLists.txt`:** вказано `source/source_loader.cxx` і `file/file.cxx` замість `common/source/source_loader.cxx` і `common/file/file.cxx`.
5. **Застарілі шляхи тестів у `compiler/tkc_frontend/CMakeLists.txt`:**
   - `source_loader_test` вказує `common/source/tests/test_source_loader.cxx` замість `common/tests/test_source_loader.cxx`.
   - `add_test` передає `${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader` замість `${CMAKE_CURRENT_SOURCE_DIR}/common/tests/fixtures/source_loader`.
6. **Застаріла ціль лінкування `tkc_parser`:** `parser_test` лінкує `tkc_parser` замість `tkc_frontend`.
7. **Примітки щодо назв цілей:** `tkc_gst` відображає стару назву *Global Symbol Table*; `tkc_diagnostic` — в однині порівняно з каталогом `tkc_diagnostics/`.
8. **Відсутні `target_link_libraries`:** `tkc_frontend`, `tkc_safetifier`, `tkc_gst` і `tkc_diagnostic` не декларують власних міжбібліотечних залежностей і шляхів до заголовків.

### 4.2 Опції компілятора (`cmake/compiler_options.cmake`)

```cmake
function(set_compiler_options tkc)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        target_compile_options(${TARGET_NAME} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    target_compile_options(tkc PRIVATE
        $<$<CONFIG:Debug>:-O0>
        $<$<CONFIG:Release>:-O3>)
endfunction()
```

- **Помилка:** Параметр функції має ім’я `tkc`, але рядок 5 посилається на невизначене `${TARGET_NAME}`, а рядок 15 жорстко фіксує `tkc`.
- **Не використовується:** `set_compiler_options()` ніде не викликається.

### 4.3 Метадані `eco.toml` проти фактичного коду

| Поле в `eco.toml` | Значення | Перевірена реальність |
|---|---|---|
| `[compiler.components] safetifier` | `true` | Часткова основа; дефекти збирання та логіки |
| `[compiler.components] codegen` | `false` | Підтверджено відсутність |
| `[features] limits`, `temp`, `ods`, `type_inference` | `"planned"` | Підтверджено відсутність |
| `[build] test_directory` | `"tests"` | Тести фактично знаходяться у `compiler/tkc_frontend/{common,lexer,parser}/tests/` |
| `[development] ci` | `true` | Файли workflow `.github/` локально відсутні |

## 5. Публічний API та інтерфейси

Це не C++ API; інтерфейсом збирання є цілі CMake та функція `set_compiler_options(...)`.

## 6. Приклади та сценарії використання

Стандартні команди CMake (наразі заблоковані перевіреними дефектами CMake та компіляції зі списку [Перевірені проблеми](verified-issues.md)):

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## 7. Обмеження

- **Не конфігурується / не збирається у поточному вигляді** через подвійний `add_subdirectory`, відсутні цілі `tkc`/`tkc_includes`, застарілі шляхи у `tkc_frontend/CMakeLists.txt` і дефекти C++, описані у [Перевірених проблемах](verified-issues.md).
- **Функція `set_compiler_options()` має помилку і не використовується.**
- **Немає виконуваної цілі `tkc`** або правил інсталяції.

---

**Пов’язані матеріали:** [Індекс розробки](index.md) · [Тестування](testing.md) · [Перевірені проблеми](verified-issues.md) · [Еволюція репозиторію](../architecture/repository-evolution.md)
