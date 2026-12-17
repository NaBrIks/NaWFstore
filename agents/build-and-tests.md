# NaWFstore Build Switches, Packaging & Tests

> **Authoritative (`STOP`):** Governs `CMakeLists.txt`, `idf_component.yml`, `library.json`, compile definitions, and `tests/`. Human-facing guide: [`readme_integration.md`](../docs/readme_integration.md).

## Component Isolation & Packaging

- **Clean isolated builds:** `NaWFstore` must build cleanly from an isolated `git clone` with zero cross-repo `../` paths or consumer dependencies in committed build files.
- **ESP-IDF (`CMakeLists.txt`, `idf_component.yml`):**
  - Requires `idf: ">=5.5"`.
  - Always compiles `src/core/manager.cpp` and `ports/esp_idf/wifi_driver.cpp` with `REQUIRES esp_wifi esp_event esp_netif esp_timer`.
  - Appends `ports/esp_idf/nvs_store.cpp` and `nvs_flash` when `NAWFSTORE_WITH_NVS` is `ON`.
  - Appends `adapters/console/console.cpp` when `NAWFSTORE_WITH_CONSOLE` is `ON`.
  - Exports `include/` as `INCLUDE_DIRS` and enables `cxx_std_20` `PUBLIC`.
- **PlatformIO (`library.json`):**
  - Targets `frameworks = ["espidf"]`, `platforms = ["espressif32"]`, compiles `src/core/`, `ports/esp_idf/`, and `adapters/console/` with `-std=gnu++20`.
  - Consumers using `library.json` must use identical `NAWFSTORE_*` compile definitions for both library and consumer and list required ESP-IDF SDK dependencies (`esp_wifi`, `esp_event`, `esp_netif`, `esp_timer`, `nvs_flash`).

## Compile Switches (`CMakeLists.txt` & `NaWFstore.hpp`)

| Option / Define | Default | Effect |
|---|---|---|
| `NAWFSTORE_MAX_PROFILES` | `5` | Maximum profiles permitted when adding new profiles (`static_assert` range `1..8`); reading/editing/deleting up to `8` existing stored profiles remains supported |
| `NAWFSTORE_WITH_NVS` | `ON` / `1` | Builds `NvsProfileStore` and links `nvs_flash` |
| `NAWFSTORE_WITH_CONSOLE` | `ON` / `1` | Builds portable `Console` adapter |
| `NAWFSTORE_WITH_SOFTAP` | `ON` / `1` | Enables SoftAP support in `Manager::start_ap()` and `EspIdfWifiDriver` |
| `NAWFSTORE_WITH_BOOTSTRAP` | `ON` / `1` | Applies caller `bootstrap` config in `Manager::initialize()` when storage is missing |
| `NAWFSTORE_WITH_WEB` | `ON` / `1` | Public compatibility compile definition for application-side web adapters; no web code lives in `NaWFstore` |

Keep `NAWFSTORE_MAX_PROFILES=5` as the workspace default. Do not change defaults without updating `CMakeLists.txt`, `NaWFstore.hpp`, and matching documentation.

## Host Unit Tests (`tests/CMakeLists.txt`)

`tests/CMakeLists.txt` builds four host C++20 CTest targets without requiring ESP-IDF hardware or SDK:

- `core` (`core_test.cpp` + `src/core/manager.cpp`)
- `single_profile` (`core_test.cpp` + `src/core/manager.cpp` with `NAWFSTORE_MAX_PROFILES=1`)
- `nvs` (`nvs_test.cpp` + `src/core/manager.cpp` + `ports/esp_idf/nvs_store.cpp` against `tests/fakes/{esp_err.h,nvs.h}`)
- `console` (`console_test.cpp` + `adapters/console/console.cpp`)

Build directory `build/` is gitignored; prefer building host test binaries into an out-of-tree build folder or ignored `build/` and never commit test artifacts.

## Shared Board Flash Constraint

- On shared 16 MiB ESP32-S3 LCD7 hardware used alongside sibling firmwares (`NaDash`, `NaFlexDeck`), preserve the `nvs` partition at `0x9000` with size `0x6000` (24 KiB), namespace `nawfstore`, keys `cfg0`/`cfg1`, and format `NWF1`. Verify chip/MAC, partition table, and active OTA slot before flashing any test firmware.
