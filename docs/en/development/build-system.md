# Build System

**Language:** English | [Українська](../../uk/development/build-system.md)

---

## 1. Introduction

**Location:** `CMakeLists.txt`, `cmake/compiler_options.cmake`, component `CMakeLists.txt` files, and `eco.toml`

TK Language uses **CMake >= 3.20** with **C++20** (`CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`).

## 2. Purpose and Responsibilities

Coordinate modular static-library targets across compiler subsystems, expose include directories via `target_include_directories`, and register CTest unit tests when `BUILD_TESTING` is enabled.

## 3. Architecture

### 3.1 Actual CMake Target Map

| Target | Type | `CMakeLists.txt` | Sources | Links |
|---|---|---|---|---|
| `tkc_frontend` | `STATIC` | `compiler/tkc_frontend/CMakeLists.txt` | `source/source_loader.cxx` *(stale!)*, `file/file.cxx` *(stale!)*, `lexer/src/{lexer,read_identifiers,read_operators}.cxx`, `parser/src/{memory,expressions,statements}.cxx` | — |
| `tkc_gst` | `STATIC` | `compiler/tkc_global_object_register/CMakeLists.txt` | `src/global_symbol_table.cxx` | — |
| `tkc_ir` | `STATIC` | `compiler/tkc_ir_middleend/CMakeLists.txt` | `ir/ir.cxx`, `ir/alloc_free.cxx` | `tkc_includes` *(undefined!)* |
| `tkc_semantic` | `STATIC` | `compiler/tkc_static_analysis/semantic/CMakeLists.txt` | `analyzer/{analyzer,statements,expressions,variables}.cxx`, `type/type.cxx`, `symbol/symbol.cxx`, `symboltable/smb.cxx` | `tkc_includes` *(undefined!)* |
| `tkc_safetifier` | `STATIC` | `compiler/tkc_static_analysis/safetifier/CMakeLists.txt` | `cfg/analysis/cfg.cxx`, `cfg/analysis/dataflow/{dataflow,dataflowstate,transfer_functions}.cxx`, `cfg/analysis/dataflow/solver/solver.cxx`, `sair/analyses/uaf/uaf.cxx` | — |
| `tkc_sftr_state` | `STATIC` | `compiler/tkc_static_analysis/safetifier/state/CMakeLists.txt` | `src/allocation.cxx`, `src/memory_state_merging.cpp`, `src/pointer.cpp` | `tkc_includes` *(undefined!)* |
| `tkc_diagnostic` | `STATIC` | `compiler/tkc_diagnostics/CMakeLists.txt` | `src/diagnostic_code_generator.cxx`, `src/throw_diagnostic.cxx` | — |
| `source_loader_test` | `EXECUTABLE` | `compiler/tkc_frontend/CMakeLists.txt` (under `BUILD_TESTING`) | `common/source/tests/test_source_loader.cxx` *(stale!)* | `tkc_frontend` |
| `parser_test` | `EXECUTABLE` | `compiler/tkc_frontend/CMakeLists.txt` (under `BUILD_TESTING`) | `parser/tests/test_parser.cxx` | `tkc_parser` *(undefined!)* |
| `lexer_test` | `EXECUTABLE` | `compiler/tkc_frontend/CMakeLists.txt` (under `BUILD_TESTING`) | `lexer/tests/test_lexer.cxx` | `tkc_frontend` |

## 4. Internal Implementation

### 4.1 Verified CMake Defects

1. **Duplicate `add_subdirectory(compiler/tkc_frontend)`** in root `CMakeLists.txt` (called on both line 11 and line 15).
2. **Undefined target `tkc` in root `CMakeLists.txt`:** Line 22 calls `target_include_directories(tkc INTERFACE ...)` without ever calling `add_library(tkc INTERFACE)`.
3. **Undefined target `tkc_includes`:** `tkc_ir`, `tkc_semantic`, and `tkc_sftr_state` still call `target_link_libraries(... PUBLIC tkc_includes)`, which was removed from root `CMakeLists.txt`.
4. **Stale source paths in `compiler/tkc_frontend/CMakeLists.txt`:** Lists `source/source_loader.cxx` and `file/file.cxx` instead of `common/source/source_loader.cxx` and `common/file/file.cxx`.
5. **Stale test paths in `compiler/tkc_frontend/CMakeLists.txt`:**
   - `source_loader_test` lists `common/source/tests/test_source_loader.cxx` instead of `common/tests/test_source_loader.cxx`.
   - `add_test` passes `${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/source_loader` instead of `${CMAKE_CURRENT_SOURCE_DIR}/common/tests/fixtures/source_loader`.
6. **Stale link target `tkc_parser`:** `parser_test` links `tkc_parser` instead of `tkc_frontend`.
7. **Target name notes:** `tkc_gst` reflects the legacy name *Global Symbol Table*; `tkc_diagnostic` is singular vs `tkc_diagnostics/`.
8. **Missing `target_link_libraries` declarations:** `tkc_frontend`, `tkc_safetifier`, `tkc_gst`, and `tkc_diagnostic` do not declare their inter-library dependencies or include paths cleanly.

### 4.2 Compiler Options (`cmake/compiler_options.cmake`)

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

- **Bug:** Function parameter is named `tkc`, but line 5 references undefined `${TARGET_NAME}` and line 15 hardcodes `tkc`.
- **Unused:** `set_compiler_options()` is never invoked on any target.

### 4.3 `eco.toml` Metadata vs Actual Code

| Field in `eco.toml` | Value | Verified reality |
|---|---|---|
| `[compiler.components] safetifier` | `true` | Partial foundations; build & logic defects |
| `[compiler.components] codegen` | `false` | Confirmed absent |
| `[features] limits`, `temp`, `ods`, `type_inference` | `"planned"` | Confirmed absent |
| `[build] test_directory` | `"tests"` | Tests actually reside in `compiler/tkc_frontend/{common,lexer,parser}/tests/` |
| `[development] ci` | `true` | No `.github/` workflow files exist locally |

## 5. Public API and Interfaces

Not a C++ API; CMake targets and `set_compiler_options(...)` constitute the build interface.

## 6. Examples and Usage Scenarios

Standard CMake configure/build/test commands (note: currently blocked by the verified CMake and compile defects listed in [Verified Issues](verified-issues.md)):

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## 7. Limitations

- **Unconfigurable / unbuildable as-is** due to duplicate `add_subdirectory`, missing `tkc`/`tkc_includes` targets, stale paths in `tkc_frontend/CMakeLists.txt`, and C++ defects documented in [Verified Issues](verified-issues.md).
- **`set_compiler_options()` buggy and unused.**
- **No executable `tkc` target** or install rules.

---

**Related:** [Development Index](index.md) · [Testing](testing.md) · [Verified Issues](verified-issues.md) · [Repository Evolution](../architecture/repository-evolution.md)
