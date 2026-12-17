# Integration, Build Switches & Host Tests

[Русский](readme_integration.ru.md) · [Documentation Index](README.md)

## ESP-IDF Integration

`NaWFstore` targets ESP-IDF `>= 5.5` (`idf_component.yml`) and compiles as a C++20 component (`CMakeLists.txt`).

- **ESP-IDF Component Manager:** Reference the `NaWFstore` Git repository pinned to a tag or commit SHA in your application's `idf_component.yml` and require the resolved component in `CMakeLists.txt`.
- **Native CMake:** Add a checkout to `EXTRA_COMPONENT_DIRS` or fetch it at a pinned revision, using a single integration route per build.
- **SDK requirements:** `CMakeLists.txt` declares `REQUIRES esp_wifi esp_event esp_netif esp_timer`, plus `nvs_flash` when `NAWFSTORE_WITH_NVS=ON`.

## PlatformIO Integration (`framework = espidf`)

`library.json` configures PlatformIO builds (`src/core/`, `ports/esp_idf/`, `adapters/console/`, `-std=gnu++20`).

- Add a `lib_deps` entry pointing to this repository with a pinned version tag or Git SHA (for local development without modifying committed manifests, PlatformIO supports `symlink://` to an absolute library path).
- Register the ESP-IDF SDK dependencies (`esp_wifi`, `esp_event`, `esp_netif`, `esp_timer`, `nvs_flash`) in the consumer component.
- Ensure identical `NAWFSTORE_*` compile definitions are applied to both `NaWFstore` and the consumer component so header `static_assert`s and ABI layouts match.

## Compile Switches

| Switch | CMake / Define Default | Description |
|---|---|---|
| `NAWFSTORE_MAX_PROFILES` | `5` (allowed `1..8`) | Limit on adding new profiles; reading/updating/deleting up to `8` existing profiles remains enabled |
| `NAWFSTORE_WITH_NVS` | `ON` / `1` | Compiles `NvsProfileStore` (`ports/esp_idf/nvs_store.cpp`) and links `nvs_flash` |
| `NAWFSTORE_WITH_CONSOLE` | `ON` / `1` | Compiles the portable `Console` adapter (`adapters/console/console.cpp`) |
| `NAWFSTORE_WITH_SOFTAP` | `ON` / `1` | Enables SoftAP setup support (`Manager::start_ap` and `EspIdfWifiDriver::start_ap`) |
| `NAWFSTORE_WITH_BOOTSTRAP` | `ON` / `1` | Applies caller-supplied `bootstrap` profiles in `Manager::initialize()` when NVS is missing |
| `NAWFSTORE_WITH_WEB` | `ON` / `1` | Compatibility compile flag for application-owned web provisioning adapters |

## Application Wiring

1. Initialize NVS (`nvs_flash_init`) and the default ESP event loop (`esp_event_loop_create_default`) in the application.
2. Construct `NvsProfileStore`, `EspIdfWifiDriver`, and `EspClock`; call `EspIdfWifiDriver::initialize(error)`.
3. Construct `Manager` with the desired `StartupPolicy` (`application` or `stored`) and optional `ConnectionTiming`, then call `Manager::initialize(bootstrap, error)`.
4. Call `Manager::poll()` periodically from the single task that owns `Manager`.
5. Use `status().driver.connected` to detect IP acquisition, and never log or transmit `Profile::password` fields (expose password-free snapshots only).

## Portable Console Adapter

When `NAWFSTORE_WITH_CONSOLE` is enabled, feed incoming serial/terminal characters to `NaWFstore::Console::feed(char)`:

- Handles `\r\n`, `\r`, `\n`, backspace (`\b` / `127`), and lines up to 256 characters.
- Only processes lines starting with the token `wifi`.
- `wifi add` and `wifi edit <id>` trigger an interactive two-step prompt (`SSID:` followed by hidden password input) and invoke the registered `Handler` with `{"put", id, ssid, password}`, zeroing password buffers in memory immediately afterward.
- Other `wifi <subcommand> ...` lines forward `<subcommand> ...` directly to `Handler`.

## Host CMake / CTest Suite

The `tests/` directory provides standalone C++20 unit tests (`core`, `single_profile`, `nvs`, `console`) using mock ESP-IDF NVS headers in `tests/fakes/`:

```powershell
cmake -S tests -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`/build/` is gitignored; for clean repository checkouts, you may also pass an external build directory outside the repository root.
