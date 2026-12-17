# NaWFstore Documentation Layout

> **Authoritative (`STOP`):** If a change modifies behavior, contracts, or naming governed by this file, update the matching `agents/` specification in the same work before finishing.

NaWFstore follows the **NaBrIks Documentation & ADR Standard** (splitting documents by **lifespan / genre** rather than topic, paired with mandatory bilingual `.md` / `.ru.md` documentation in `docs/`).

The reasoning behind this layout lives in [`ADR_20261217_docs_genres-and-naming`](../docs/adr/ADR_20261217_docs_genres-and-naming.md).

## Folders and genres

| Path | Prefix | Language | Contents | Lifecycle |
|---|---|---|---|---|
| `agents/` | — | **English only** | Agent-facing rules: architecture invariants, C++ style, build/test contracts, documentation rules | Must match the current code; a mismatch is a bug |
| `docs/adr/` | `ADR_` | `.md` (EN) + `.ru.md` (RU) | Architectural Decision Records: context, decision, consequences, rejected alternatives | **Immutable** once accepted |
| `docs/plans/` | `PLAN_` | `.md` (EN) + `.ru.md` (RU) | Work plans with an explicit status line (`in progress` / `closed`) | Edited while active, marked `closed` when done |
| `docs/ideas/` | `IDEA_` | `.md` (EN) + `.ru.md` (RU) | Early proposals and exploration notes | Become a `PLAN_` / `ADR_` or are retired |
| `docs/reviews/` | `REVIEW_` | `.md` (EN) + `.ru.md` (RU) | Point-in-time audits and verification snapshots | **Immutable** once recorded |
| `docs/` | `readme_` | `.md` (EN) + `.ru.md` (RU) | Living user- and developer-facing guides (`README.md` / `README.ru.md` as index) | Edited to stay accurate |

## File naming format

Dated records (`docs/adr/`, `docs/plans/`, `docs/ideas/`, `docs/reviews/`) use:

```text
GENRE_YYYYMMDD_<zone>_<short-name>.md
GENRE_YYYYMMDD_<zone>_<short-name>.ru.md
```

- Same-day collision suffix: `YYYYMMDD-2`, `YYYYMMDD-3`, etc. Always check `git log --all` before choosing a date slot across branches.
- Two to four lowercase hyphenated words for `<short-name>`.
- Use `git mv` whenever renaming or moving tracked documentation so Git history survives.

## Closed `zone` list

Derived from `NaWFstore` subsystems:

| Zone | Scope |
|---|---|
| `core` | `include/NaWFstore/NaWFstore.hpp`, `src/core/manager.cpp`: `Manager`, `Config`, `Profile`, `ApConfig`, `ConnectionTiming`, `StartupPolicy`, `Status`, `validate()`, `IProfileStore`, `IWifiDriver`, `IClock` |
| `nvs` | `include/NaWFstore/detail/Nwf1.hpp`, `include/NaWFstore/NvsProfileStore.hpp`, `ports/esp_idf/nvs_store.cpp`: `NWF1` binary codec, `NvsProfileStore`, dual-slot `cfg0`/`cfg1`, CRC-32, generation monotonicity, readback verification |
| `wifi` | `include/NaWFstore/EspIdfWifiDriver.hpp`, `ports/esp_idf/wifi_driver.cpp`: `EspIdfWifiDriver`, `EspClock`, `WIFI_STORAGE_RAM`, STA/AP/APSTA mode transitions, `WIFI_EVENT`/`IP_EVENT` handling |
| `console` | `include/NaWFstore/Console.hpp`, `adapters/console/console.cpp`: transport-independent `Console` parser, line editing, hidden-password `wifi add`/`edit` flow, password buffer scrubbing |
| `build` | `CMakeLists.txt`, `idf_component.yml`, `library.json`, `uncrustify.cfg`, compile switches (`NAWFSTORE_WITH_*`, `NAWFSTORE_MAX_PROFILES`), and host CMake/CTest unit tests (`tests/`) |
| `docs` | Documentation layout, bilingual conventions, naming rules, ADR and guide indexes |

A new zone is added only by updating this rule and creating or superseding the documentation ADR, never ad hoc.

## Rules that matter

1. **Never edit an accepted `ADR_` or a `REVIEW_`.** If a decision changes, create a new `ADR_` that supersedes the old one and add a single line in the old file pointing to the replacement (`Superseded by ADR_YYYYMMDD_<zone>_<short-name>.md`).
2. **Status lines** belong only in `ADR_` (`accepted` / `superseded by ...`) and `PLAN_` (`in progress` / `closed`). Do not invent statuses for other genres.
3. **Never use the word `DESIGN`** in filenames or document genres — separate intent (`ADR_`), current design reality (`agents/`, `readme_`), and work items (`PLAN_`).
4. **Bilingual `.md` / `.ru.md` pairing (`docs/`):**
   - English uses `<stem>.md`; Russian uses `<stem>.ru.md` with the **exact same base filename stem**.
   - Place mutual `English` / `Русский` language links at the top of both files.
   - Update both language versions together and verify relative links after edits or renames.
5. **Agent rules stay English-only (`agents/`):** `agents/*.md` enters LLM prompts directly, so it stays in English. Human-facing Russian explanations belong in `docs/readme_<topic>.ru.md` paired with `docs/readme_<topic>.md`.
6. **Keep `agents/` synchronized with code:** If a code change alters behavior, public contracts, build switches, or style/documentation rules governed by `agents/*.md`, update the matching `agents/` file in the same change.
7. **Public repository hygiene:** Never include personal local filesystem paths, real device hardware IDs, LAN topology, or credentials in committed documentation, fixtures, or examples.
