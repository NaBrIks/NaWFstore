# NaWFstore Architecture & Invariants

> **Authoritative (`STOP`):** Must accurately reflect the implemented codebase in `include/`, `src/`, `ports/`, and `adapters/`. Human-facing guides: [`readme_architecture.md`](../docs/readme_architecture.md) and [`readme_nvs_storage.md`](../docs/readme_nvs_storage.md).

## Layering & Ownership Boundaries

- **Portable C++20 core (`include/NaWFstore/NaWFstore.hpp`, `src/core/manager.cpp`):** Depends only on the C++ standard library and injected abstract interfaces (`IProfileStore`, `IWifiDriver`, `IClock`). Never include ESP-IDF headers, RTOS primitives, HTTP/web server code, or display logic in `src/core/` or `NaWFstore.hpp`.
- **Portable wire codec (`include/NaWFstore/detail/Nwf1.hpp`):** Header-only `NaWFstore::detail::nwf1` encoder/decoder shared by `NvsProfileStore` and tests/consumers without ESP-IDF dependencies.
- **ESP-IDF ports (`ports/esp_idf/`):**
  - `nvs_store.cpp` (`NvsProfileStore`) implements `IProfileStore` over ESP-IDF NVS.
  - `wifi_driver.cpp` (`EspIdfWifiDriver`, `EspClock`) implements `IWifiDriver` and `IClock` over `esp_wifi`, `esp_netif`, `esp_event`, and `esp_timer`.
- **Console adapter (`adapters/console/console.cpp`, `include/NaWFstore/Console.hpp`):** Transport-independent character stream parser; callers supply UART/USB/socket I/O and command `Handler`/`Output` callbacks.
- **Consumer-owned policy:** Web endpoints, UI screens, task scheduling, OTA/flash layout, and provisioning transports live in consumer applications. `NAWFSTORE_WITH_WEB` is a compile-time compatibility flag for consumer adapters only.

## Concurrency & Driver State

- **Single-owner `Manager`:** Callers must serialize all `Manager` method calls (`initialize`, `put_profile`, `remove_profile`, `set_startup`, `enable`, `disable`, `connect`, `start_ap`, `stop_ap`, `poll`, `status`, `config`) in one task/thread and copy `Status` for other tasks.
- **`EspIdfWifiDriver` synchronization:** Protects `DriverStatus` and `expected_ssid_` across ESP event loop callbacks and `snapshot()` with `std::mutex`.
- **SSID verification on IP acquisition:** `IP_EVENT_STA_GOT_IP` marks `connected = true` only when `station_started` is true and `esp_wifi_sta_get_ap_info()` matches `expected_ssid_`.
- **RAM-only SDK Wi-Fi config:** `EspIdfWifiDriver::initialize()` calls `esp_wifi_set_storage(WIFI_STORAGE_RAM)` and `apply_mode()` calls `esp_wifi_set_ps(WIFI_PS_NONE)`. SDK internal Wi-Fi NVS blobs are never used for credentials.

## Startup Policies, Validation & Retry Scheduler

- **`StartupPolicy::application` (default):** `initialize()` applies `bootstrap.startup_enabled` and `bootstrap.startup_window_seconds` in RAM. `set_startup()` updates RAM only without writing NVS. `commit()` preserves the previously loaded/seeded `stored_startup_enabled_` and `stored_startup_seconds_` when persisting profile changes.
- **`StartupPolicy::stored`:** `initialize()` loads and persists `startup_enabled` and `startup_window_seconds` alongside profiles; `set_startup()` persists to `IProfileStore` before updating in-memory `config_`.
- **Capacity invariants:**
  - `stored_profile_capacity = 8` is the maximum profile count supported by `validate()` and `NWF1`.
  - `NAWFSTORE_MAX_PROFILES` defaults to `5` (`static_assert` range `1..8`) and restricts *adding* new profiles in `initialize()` (missing storage) and `put_profile()` (new ID). Builds with a lower admission cap still load, retain, connect to, edit in place, and remove up to `8` pre-existing profiles.
- **Validation rules (`validate()`):**
  - `profiles.size() <= 8` and `startup_window_seconds <= 86400`.
  - Each profile: `id != 0` and unique across `profiles`; `ssid` non-empty, `<= 32` bytes, no `'\0'`; `password` has no `'\0'` and length `0` (open) or `8..64` bytes (64-byte passwords must be valid hexadecimal PSKs).
- **Timers & reconnect loop (`poll()`):**
  - `enable(0)` enables STA indefinitely; `enable(1..86400)` sets a session deadline. On expiry, `poll()` calls `disable()`, stopping both STA and SoftAP (`stop_ap()` + `set_station(false)`).
  - `start_ap()` (`NAWFSTORE_WITH_SOFTAP`) validates non-empty `ssid` (`<= 32` B), WPA2-PSK `password` (`8..63` B), `seconds <= 86400` (default `300`), and tracks an independent `ap_deadline_`.
  - Enabled profiles are tried in descending `priority` order (`std::stable_sort` preserves configuration order on ties). Active connections are kept without roaming. Default `ConnectionTiming`: `attempt_ms = 20000`, `next_profile_ms = 250`, `retry_cycle_ms = 15000`.
  - `put_profile()` keeps an active link and schedules an immediate retry on the next `poll()` if enabled, disconnected, and no attempt is active. `remove_profile()` of `current_profile` disconnects immediately and triggers retry.

## NWF1 Persistence & Storage Safety (`NvsProfileStore`)

- **Namespace & keys:** Default NVS namespace `"nawfstore"`, alternating keys `"cfg0"` and `"cfg1"`, max blob size `detail::nwf1::max_blob = 2048` bytes.
- **Wire layout (`NWF1`, little-endian):** `'N','W','F','1'` (4 B) + `generation` (8 B, `>= 1`) + `startup_enabled` (1 B, `0`/`1`) + `startup_window_seconds` (4 B) + `profile_count` (1 B, `0..8`) + profiles (`id` 4 B, `priority` 2 B signed two's complement, `enabled` 1 B, `ssid` 1 B len + bytes, `password` 1 B len + bytes) + IEEE 802.3 `crc32` (4 B, `0xedb88320`). Minimum valid size: 22 bytes.
- **Load semantics:** Scans both slots and selects the valid blob with the highest `generation`. If the newest slot fails validation/CRC, falls back to the previous valid generation. If any blob exists and none are valid, returns `LoadResult::error` (`"nvs_configuration_invalid"`) without modifying NVS; `Manager::initialize()` fails closed rather than overwriting with bootstrap.
- **Empty vs missing:** Missing namespace or empty slots return `LoadResult::missing` (allowing optional `NAWFSTORE_WITH_BOOTSTRAP` seeding). An explicitly saved empty profile list decodes as `LoadResult::loaded` and is never overwritten by `bootstrap`.
- **Save semantics:** Writes `generation + 1` to the inactive slot, calls `nvs_commit()`, and retries `read_blob()` up to 3 times requiring exact byte-for-byte equality. On commit or readback failure, clears `loaded_` and returns `"nvs_save_uncertain"` so stale RAM cannot overwrite a potentially durable candidate before reboot.
- **Hard prohibitions:** `NaWFstore` must never erase NVS (`nvs_flash_erase*` / `nvs_erase_*`) or mount/touch SPIFFS.

## Console & Secret Hygiene

- `Console::feed()` accepts `\r\n`, `\r`, `\n`, and `\b`/DEL (`127`), caps lines at 256 characters (zeroing and resetting on overflow), ignores commands without leading token `"wifi"`, intercepts `wifi add` / `wifi edit [id]` into a two-step SSID + hidden-password prompt emitting `{"put", id, ssid, password}`, and zeroes password strings (`'\0'`) after handler return or overflow.
- `Status` and `DriverStatus` never carry passwords; callers must not log or expose secrets in diagnostics or examples (`**/wifi_secret.hpp` is gitignored).
