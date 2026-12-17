# NVS Storage & `NWF1` Format

[Русский](readme_nvs_storage.ru.md) · [Documentation Index](README.md)

`NvsProfileStore` persists Wi-Fi profiles and optional startup policy in ESP-IDF NVS using the dual-slot, CRC-checked `NWF1` binary format defined in [`include/NaWFstore/detail/Nwf1.hpp`](../include/NaWFstore/detail/Nwf1.hpp).

## Partition, Namespace & Keys

- **Default NVS partition & namespace:** `nvs` partition, namespace `"nawfstore"` (configurable via `NvsProfileStore(name_space)`).
- **Alternating keys:** `"cfg0"` and `"cfg1"`, each limited to `detail::nwf1::max_blob = 2048` bytes.
- **Shared 16 MiB ESP32-S3 LCD7 board rule:** Preserve the installed `nvs` partition at offset `0x9000` with size `0x6000` (24 KiB). Always verify the partition table and active app slot before flashing. On dedicated boards, preserve that board's provisioned partition layout.
- **No destructive operations:** `NaWFstore` never calls `nvs_flash_erase` / `nvs_erase_*` and never mounts or modifies SPIFFS.

## `NWF1` Binary Layout (Little-Endian)

Minimum valid blob size is `22` bytes (0 profiles); maximum allowed size is `2048` bytes.

| Offset / Order | Field | Size (bytes) | Constraints / Encoding |
|---|---|---|---|
| `0..3` | Magic | 4 | ASCII `'N'`, `'W'`, `'F'`, `'1'` |
| `4..11` | `generation` | 8 | `uint64_t` LE, must be `>= 1` |
| `12` | `startup_enabled` | 1 | `0` or `1` |
| `13..16` | `startup_window_seconds` | 4 | `uint32_t` LE, `0..86400` |
| `17` | `profile_count` | 1 | `0..8` (`stored_profile_capacity`) |
| Repeating (`profile_count` times) | `id` | 4 | `uint32_t` LE, non-zero and unique |
| | `priority` | 2 | `int16_t` LE two's complement |
| | `enabled` | 1 | `0` or `1` |
| | `ssid_len` + `ssid` | 1 + N | `1 <= N <= 32`, no `'\0'` bytes |
| | `password_len` + `password` | 1 + M | `M == 0` (open) or `8 <= M <= 64`, no `'\0'`; `M == 64` requires hex digits only |
| Trailing 4 bytes | `crc32` | 4 | IEEE 802.3 CRC-32 (`0xedb88320`) over all preceding bytes |

## Dual-Slot Atomicity & Recovery

1. **Loading (`NvsProfileStore::load`):**
   - Reads both `"cfg0"` and `"cfg1"`, decodes and validates each slot (magic, length, CRC-32, `validate()`), and selects the valid blob with the highest `generation`.
   - If the newer slot is corrupted, `load()` transparently falls back to the previous valid generation.
   - If the namespace or both keys do not exist, `load()` returns `LoadResult::missing` (allowing optional bootstrap seeding when `NAWFSTORE_WITH_BOOTSTRAP` is enabled).
   - If at least one blob exists on flash and neither slot is valid, `load()` returns `LoadResult::error` (`"nvs_configuration_invalid"`) without modifying flash; `Manager::initialize()` fails closed instead of overwriting corrupted storage with `bootstrap`.
   - An explicitly saved empty profile list (`profile_count == 0`) decodes as `LoadResult::loaded` and is **never** repopulated from `bootstrap`.
2. **Saving (`NvsProfileStore::save`):**
   - Encodes `generation + 1` and writes to the **inactive** slot, preserving the previous valid generation in the other slot.
   - Calls `nvs_commit()` and reads back the written key up to 3 attempts, verifying byte-for-byte equality.
   - If `nvs_commit()` fails or readback does not match, `NvsProfileStore` marks `loaded_ = false` and returns `"nvs_save_uncertain"`. Because the new candidate might already be durable in flash, callers must restart firmware to reload from NVS before attempting another write (subsequent `save()` calls return `"nvs_store_not_writable"`).

## Profile Capacity: `NAWFSTORE_MAX_PROFILES` vs `stored_profile_capacity`

- `stored_profile_capacity` is `8` profiles (protocol and `validate()` ceiling).
- `NAWFSTORE_MAX_PROFILES` defaults to `5` (`1..8` enforced by `static_assert`) and restricts **adding new profiles**:
  - `Manager::initialize()` rejects a `bootstrap` config exceeding `NAWFSTORE_MAX_PROFILES` when storage is missing.
  - `Manager::put_profile()` rejects inserting a new profile ID when `profiles.size() >= NAWFSTORE_MAX_PROFILES`.
- Every build, regardless of `NAWFSTORE_MAX_PROFILES`, can load, connect to, edit in place, and delete pre-existing NVS configurations containing up to `8` profiles.

## Credential Security at Rest

- `EspIdfWifiDriver` configures `WIFI_STORAGE_RAM` so ESP-IDF does not duplicate credentials into its internal Wi-Fi NVS namespace.
- Credentials stored inside `nawfstore` (`cfg0` / `cfg1`) are CRC-checked, not encrypted by `NaWFstore` itself; device-level ESP-IDF NVS encryption must be enabled when hardware protection at rest is required.
- Keep real SSIDs and passwords out of Git (`**/wifi_secret.hpp` is gitignored) and out of `Status`, logs, or remote diagnostics.
