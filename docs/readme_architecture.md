# NaWFstore Architecture & Lifecycle

[Русский](readme_architecture.ru.md) · [Documentation Index](README.md)

NaWFstore separates Wi-Fi profile state, retry scheduling, and session timers (portable C++20 core) from ESP-IDF NVS/radio ports and transport adapters.

## Layer Overview

```mermaid
flowchart TB
    App["Consumer Application (UI, HTTP, Task Loop, Provisioning)"] --> Mgr["Manager (include/NaWFstore/NaWFstore.hpp, src/core/manager.cpp)"]
    App --> Con["Console Adapter (adapters/console/console.cpp)"]
    Con --> App
    Mgr --> StoreIf["IProfileStore Interface"]
    Mgr --> WifiIf["IWifiDriver Interface"]
    Mgr --> ClockIf["IClock Interface"]
    StoreIf --> Nvs["NvsProfileStore (ports/esp_idf/nvs_store.cpp)"]
    Nvs --> Nwf1["NWF1 Binary Codec (include/NaWFstore/detail/Nwf1.hpp)"]
    WifiIf --> Driver["EspIdfWifiDriver (ports/esp_idf/wifi_driver.cpp)"]
    ClockIf --> Clock["EspClock (esp_timer)"]
```

- **Portable core (`include/NaWFstore/NaWFstore.hpp`, `src/core/manager.cpp`):** Uses only standard C++20 and injected `IProfileStore`, `IWifiDriver`, and `IClock` interfaces. It contains no ESP-IDF, RTOS, HTTP, or display code.
- **ESP-IDF ports (`ports/esp_idf/`):** `NvsProfileStore` persists `NWF1` blobs in NVS; `EspIdfWifiDriver` and `EspClock` wrap `esp_wifi`, `esp_netif`, `esp_event`, and `esp_timer`.
- **Console adapter (`adapters/console/console.cpp`):** Transport-independent character parser (`Console::feed`) with hidden password prompting and buffer scrubbing; callers supply UART/USB/socket I/O and command execution.

## Single-Owner Concurrency Model

- `Manager` is a **single-owner API**: the application must serialize all calls to `Manager` (`initialize`, `put_profile`, `remove_profile`, `set_startup`, `enable`, `disable`, `connect`, `start_ap`, `stop_ap`, `poll`, `status`, `config`) from one owning task and copy the returned `Status` value when publishing to other tasks.
- `EspIdfWifiDriver` synchronizes `DriverStatus` and `expected_ssid_` across ESP-IDF `WIFI_EVENT` / `IP_EVENT` handlers and `snapshot()` using an internal `std::mutex`.
- Station configuration uses `WIFI_STORAGE_RAM` and `WIFI_PS_NONE`; credentials are not written to ESP-IDF's internal Wi-Fi NVS keys.
- `IP_EVENT_STA_GOT_IP` marks `DriverStatus::connected = true` only when `station_started` is true and the associated AP SSID (`esp_wifi_sta_get_ap_info`) matches `expected_ssid_`.

## Startup Policies (`StartupPolicy`)

| Policy | Behavior at `initialize()` | Behavior of `set_startup()` | Profile edit (`put_profile` / `remove_profile`) |
|---|---|---|---|
| `StartupPolicy::application` *(default)* | Applies caller `bootstrap.startup_enabled` and `bootstrap.startup_window_seconds` in RAM | Updates RAM only; does not write to storage | Preserves pre-existing NWF1 `startup_enabled` and `startup_window_seconds` in storage |
| `StartupPolicy::stored` | Loads startup settings from storage (or seeds from `bootstrap` when missing) | Persists new startup settings to storage before updating RAM | Saves current `startup_enabled` and `startup_window_seconds` alongside profiles |

When multiple firmwares share one board NVS (for example `NaDash` using `StartupPolicy::stored` and `NaFlexDeck` managing its own startup policy via `StartupPolicy::application`), `StartupPolicy::application` lets a consumer add or edit Wi-Fi profiles without overwriting the other firmware's persisted startup flags.

## Retry Scheduler & Session Timers

- **Profile priority:** Enabled profiles are ordered by descending `priority` using `std::stable_sort` (ties preserve stored order).
- **Retained link:** Once connected (`DriverStatus::connected == true`), `poll()` keeps the active association and does not roam to another profile.
- **Timing defaults (`ConnectionTiming`):**
  - `attempt_ms`: `20000` ms per connection attempt
  - `next_profile_ms`: `250` ms delay before trying the next enabled profile
  - `retry_cycle_ms`: `15000` ms delay after completing a full cycle of enabled profiles
- **Station session timer:** `enable(0)` enables STA indefinitely (`remaining_seconds == 0` while enabled). `enable(1..86400)` sets a session deadline; expiry invokes `disable()`, stopping both STA and SoftAP.
- **SoftAP timer:** `start_ap(ApConfig)` (`NAWFSTORE_WITH_SOFTAP`) enforces non-empty `ssid` (`<= 32` B), WPA2-PSK `password` (`8..63` B), `seconds <= 86400` (default `300`), `max_connection = 4`, `channel = 1`, and manages an independent `ap_deadline_`.
- **Interactive edits:** `put_profile()` preserves a working link and schedules an immediate attempt if Wi-Fi is enabled, disconnected, and no attempt is running. `remove_profile()` of `current_profile` disconnects immediately and schedules a retry.
