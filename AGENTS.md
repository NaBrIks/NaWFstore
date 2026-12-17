# NaWFstore

Before modifying code or documentation, read the authoritative English rules in `agents/`:

- [`agents/documentation.md`](agents/documentation.md) — documentation lifespan genres, closed `<zone>` list, bilingual `.md`/`.ru.md` rules, and [`ADR_20261217_docs_genres-and-naming`](docs/adr/ADR_20261217_docs_genres-and-naming.md)
- [`agents/architecture.md`](agents/architecture.md) — layer boundaries, `Manager` ownership, `StartupPolicy`, `NWF1` persistence, and safety invariants
- [`agents/code_style.md`](agents/code_style.md) — C++20 style, SPDX headers, and Uncrustify `0.83.0_f` profile (`uncrustify.cfg`)
- [`agents/build-and-tests.md`](agents/build-and-tests.md) — ESP-IDF / PlatformIO packaging, compile switches, host CTest suite, and shared NVS flash constraints

Core invariants:

- This is an independent MIT library extracted from `ESP32-BLETPMS-and-more` at `de88eb1` (see [`PROVENANCE.md`](PROVENANCE.md)).
- Keep the portable core (`include/NaWFstore/NaWFstore.hpp`, `src/core/`) independent of ESP-IDF and application code. Keep web, display, and product policy in consumers.
- Preserve `NWF1` read/write compatibility and the previous valid generation. Never erase NVS or mount SPIFFS.
- Preserve secret-free source, examples, documentation, and diagnostics. Keep `agents/*.md` synchronized with code changes.
- See [`docs/README.md`](docs/README.md) and [`README.md`](README.md) / [`README.ru.md`](README.ru.md) for human-facing guides.
