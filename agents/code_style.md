# NaWFstore C/C++ Code Style

> **Authoritative (`STOP`):** Applies to all maintained C/C++ headers, sources, and tests in `include/`, `src/`, `ports/`, `adapters/`, and `tests/`.

## Language Standard & Licensing

- **C++20** (`cxx_std_20` in `CMakeLists.txt` and `tests/CMakeLists.txt`, `-std=gnu++20` in `library.json`).
- Retain SPDX headers on every owned C/C++ file:
  ```cpp
  // SPDX-FileCopyrightText: 2026 Oleg Kozhevnikov
  // SPDX-License-Identifier: MIT
  ```
- Retain `# SPDX-License-Identifier: MIT` in `CMakeLists.txt` files and preserve provenance attribution in [`PROVENANCE.md`](../PROVENANCE.md).

## Uncrustify Profile (`uncrustify.cfg`)

`NaWFstore` uses the workspace Uncrustify `0.83.0_f` configuration checked in at [`uncrustify.cfg`](../uncrustify.cfg). Do not introduce a competing `.clang-format` configuration.

Key formatting rules enforced by `uncrustify.cfg`:

- **Indentation & line endings:** LF (`\n`), tabs for indentation (`indent_with_tabs = 1`, width `4`), `code_width = 120`, `nl_max = 2`.
- **Braces & spacing:**
  - Opening braces on a new line for namespaces, classes, functions, `if`, `else`, `for`, `while`, `switch` (`nl_*_brace = force`).
  - Indent namespaces and classes (`indent_namespace = true`, `indent_class = true`); align `public:`/`private:` with class braces (`indent_access_spec = -4`).
  - Constructor initializer colon on a new line (`nl_constr_colon = force`, `pos_constr_colon = lead`, `indent_ctor_init_leading = 2`, `indent_ctor_init = -2`).
  - One blank line between function/method definitions, including inside classes and after one-liners (`nl_after_func_body = 2`, `nl_after_func_body_class = 2`, `nl_after_func_body_one_liner = 2`).
  - Preserve existing single-line `if` statements (`nl_if_leave_one_liners = true`, `nl_split_if_one_liner = false`, `nl_create_if_one_liner = false`).
  - No space after `if`/`for`/`while` or inside parentheses (`sp_before_sparen = remove`, `sp_inside_sparen = remove`, `sp_inside_fparen = remove`, `sp_func_*_paren = remove`).
  - Spaces around arithmetic, assignment, boolean, comparison, and ternary operators.
  - Pointer and reference tokens attach to the variable/function name (`sp_before_ptr_star = force`, `sp_after_ptr_star = remove`, `sp_before_byref = force`, `sp_after_byref = remove`), e.g. `const Config &config`, `const char *key`.

Note: Unlike consumer repos with wrapper scripts, `NaWFstore` only checks in `uncrustify.cfg`; run `uncrustify -c uncrustify.cfg --check` / `--replace --no-backup` directly when checking or formatting modified C/C++ files, and do not reformat unrelated files unless requested.
