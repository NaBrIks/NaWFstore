# ADR_20261217_docs: Documentation Genres, Naming, and Bilingual Rules

[Русский](ADR_20261217_docs_genres-and-naming.ru.md)

Status: **accepted**

In the context of `NaWFstore` being extracted as a standalone public library under the **NaBrIks** organization with only root `README.md`, `README.ru.md`, `AGENTS.md`, and `PROVENANCE.md` files, we decided to adopt the **NaBrIks Documentation & ADR Standard** (genre-and-lifespan separation combined with mandatory bilingual `.md`/`.ru.md` pairing under `docs/`), so every document's role, subsystem scope, currency, and language availability are explicit from its path and filename.

## Context

Upon extraction (`3be125b`), `NaWFstore` carried only concise root files (`README.md`, `README.ru.md`, `AGENTS.md`, `PROVENANCE.md`) with no `agents/` directory and no structured `docs/` tree. Furthermore, `README.ru.md` omitted build options and SDK component requirements covered in `README.md`, while agent-facing invariants and human-facing guides shared the root files.

Without a clear lifespan separation, future architectural decisions, execution plans, audits, living reference guides, and agent rules risk mixing together in flat files, causing drift between historical snapshots and current code. The **NaBrIks** organization standardises documentation across all public repositories using lifespan-based folders/prefixes (adapted from `SPLA`) paired with `.md` + `.ru.md` bilingual files.

## Decision

1. **Separate documentation by lifespan (genre) in both folder and prefix (`agents/documentation.md`):**
   - `agents/*.md` — authoritative agent rules that must match current code (**English only**).
   - `docs/adr/ADR_YYYYMMDD_<zone>_<short-name>(.ru).md` — **immutable** Architectural Decision Records; superseded decisions get a new `ADR_` and a single `Superseded by ADR_...` line in the old record.
   - `docs/plans/PLAN_YYYYMMDD_<zone>_<short-name>(.ru).md` — mutable execution plans carrying `in progress` or `closed` status.
   - `docs/ideas/IDEA_YYYYMMDD_<zone>_<short-name>(.ru).md` — early proposals and exploration notes.
   - `docs/reviews/REVIEW_YYYYMMDD_<zone>_<short-name>(.ru).md` — **immutable** point-in-time code audits and verification snapshots.
   - `docs/readme_<topic>(.ru).md` — living user- and developer-facing guides indexed in `docs/README(.ru).md`.
   - Same-day collisions append `-2`, `-3`, etc. (`YYYYMMDD-2`) checked across `git log --all`.
   - The word `DESIGN` is never used in filenames or document genres.
2. **Closed `<zone>` vocabulary:** `core`, `nvs`, `wifi`, `console`, `build`, `docs`.
3. **Bilingual rule for public documentation:** Every file under `docs/` (`readme_`, `ADR_`, `PLAN_`, `IDEA_`, `REVIEW_`, and `README`) is maintained as an English (`<stem>.md`) and Russian (`<stem>.ru.md`) pair with identical stems and mutual links at the top. Root `README.md` and `README.ru.md` follow the same mutual linking and parity rule.
4. **History preservation & public hygiene:** Tracked documentation renames or moves use `git mv` with original Git dates (`YYYYMMDD`), and committed files never disclose personal local filesystem paths, real device hardware IDs, LAN topology, or credentials.

## Consequences

- Agents and human contributors immediately distinguish immutable history (`ADR_`, `REVIEW_`), living documentation (`agents/`, `docs/readme_*`), and work items (`PLAN_`, `IDEA_`).
- All architectural decisions and developer guides are available in both English and Russian with synchronized stems and mutual navigation links.
- Trade-off: authors and agents must keep `.md` and `.ru.md` files synchronized under `docs/` and check `git log --all` before selecting a same-day date suffix.

## Rejected Alternatives

- **Keep all rules and reference material inside root `README.md` / `AGENTS.md`:** Rejected because root entry files grow unwieldy, mix user documentation with agent constraints, and leave no place for immutable `ADR_` records.
- **Use sequential numbered ADRs (`0001-...`) or single-language docs:** Rejected because sequential numbers collide across parallel branches, obscure dates and subsystems, and violate the public bilingual standard of `NaBrIks`.
- **Group `docs/` by topic folders only without filename prefixes:** Rejected because filenames lose their genre, date, and subsystem context outside their directory in search results and diffs.
