# Common Infrastructure and Source Location

**Language:** English | [Українська](../../uk/frontend/common-and-source-location.md)

---

## 1. Introduction

**Location:** `compiler/tkc_frontend/common/`

The `common` directory provides file loading (`file`), shared source-position tracking (`SourceLocation`), `SourceLoader` (documented separately in [SourceLoader](source-loader.md)), and the `source_loader_test` suite under `common/tests/`.

## 2. Purpose and Responsibilities

- **`file`** validates source-file extensions (`.tk` or `.tkl`), opens files in binary mode, reads their entire contents into a `std::string`, and records the filename in the global `source_location`.
- **`SourceLocation`** models a `(filename, line, column)` cursor value type used by `file`, `lexer`, `token`, `gor::object`, and `tkc_diagnostics`.

## 3. Architecture

- `file` depends on `common/sourcepos.hxx`.
- `lexer` depends on both `file/file.hxx` and `common/sourcepos.hxx`.
- `tkc_global_object_register` depends on `common/sourcepos.hxx`.
- `tkc_diagnostics` depends on `gor.hxx` and `common/sourcepos.hxx`.

## 4. Internal Implementation

### 4.1 `file::readFile(const std::string& path)` (`common/file/file.cxx`)

Execution steps:
1. Calls `source_location.setFilename(path)` **before** validating the extension or opening the file.
2. Extracts `std::filesystem::path(path).extension().string()`.
3. Rejects any extension other than `.tk` or `.tkl` by throwing `std::runtime_error("Invalid file extension: " + extension + ". Expected .tk or .tkl")`.
4. Opens `std::ifstream input(path, std::ios::binary)`. If `!input.is_open()`, throws `std::runtime_error("Cannot open file: " + path)`.
5. Copies `input.rdbuf()` into a `std::stringstream`.
6. Checks `input.bad()` and throws `std::runtime_error("Failed to read file: " + path)` on I/O failure.
7. Returns `buffer.str()`.

**Note:** Because binary mode is used, CRLF line endings (`\r\n`) are preserved verbatim; `lexer::advance()` tracks `\r`, `\n`, and `\r\n` line endings explicitly.

### 4.2 `SourceLocation` and `source_location` (`common/sourcepos.hxx`)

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

`SourceLocation` is default-constructible and copyable, so it can be embedded by value in `token` and `gor::object`.

**Note:** `line` and `column` have no default member initializers (`= 1` or `= 0`), so default-constructed `SourceLocation` objects leave `line` and `column` indeterminate until explicitly set via `setLine()` / `setColumn()`. Also, `source_location` is global mutable state—nested lexing in `SourceLoader::expandFile` overwrites it.

## 5. Public API and Interfaces

| Symbol | File | Signature |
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

## 6. Examples and Usage Scenarios

```cpp
file reader;
std::string content = reader.readFile("program.tk");
```

Note that `file::readFile` does not accept `.tk` extensions with different casing (e.g., `.TK`) because string comparison is exact.

## 7. Limitations

- **Uninitialized `line` and `column`:** Default-constructed `SourceLocation` objects leave both `uint32_t` members indeterminate.
- **Global mutable `source_location`:** `SourceLoader` and `lexer` mutate the global instance without saving/restoring parent file positions.
- **Non-atomic read error check:** Only `input.bad()` is checked (not `fail()`).
- **CMake source-path bug:** `compiler/tkc_frontend/CMakeLists.txt` references `file/file.cxx` instead of `common/file/file.cxx`.

---

**Related:** [Frontend Index](index.md) · [SourceLoader](source-loader.md) · [Lexer](lexer.md) · [Global Object Register](../global-object-register/index.md) · [Diagnostics Engine](../diagnostics/diagnostics-engine.md) · [Verified Issues](../development/verified-issues.md)
