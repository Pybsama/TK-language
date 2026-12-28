# Діагностика (`compiler/tkc_diagnostics/`)

**Мова:** Українська | [English](../../en/diagnostics/index.md)

---

## 1. Призначення

`tkc_diagnostics` містить таксономію діагностики (`subsystem`, `level`), запис `diagnostic_info` із вбудованим `gor::object`, генератор випадкових 6-символьних кодів помилок (`diagnostic_code_gen`) та консольне форматування через `diagnostics::throw_diagnostic` (`src/throw_diagnostic.cxx`).

Наразі **не** викликається з жодної іншої підсистеми компілятора.

## 2. Документи цього розділу

| Документ | Основні файли коду |
|---|---|
| [Рушій діагностики](diagnostics-engine.md) | `diagnostic_types.hxx`, `diagnostics_definitions.hxx`, `src/diagnostic_code_generator.cxx`, `src/throw_diagnostic.cxx` |

**Ціль CMake:** `tkc_diagnostic` *(однина відносно каталогу `tkc_diagnostics`)*  
**Збірний заголовок:** `include/diagnostic.hxx`

---

**Пов’язані матеріали:** [Індекс документації](../index.md) · [Глобальний реєстр об’єктів](../global-object-register/index.md) · [Спільна інфраструктура](../frontend/common-and-source-location.md) · [Система збирання](../development/build-system.md)
