# Интеграция, параметры сборки и тесты на хосте

[English](readme_integration.md) · [Оглавление документации](README.ru.md)

## Интеграция в ESP-IDF

`NaWFstore` рассчитана на ESP-IDF `>= 5.5` (`idf_component.yml`) и собирается как C++20-компонент (`CMakeLists.txt`).

- **ESP-IDF Component Manager:** укажите репозиторий `NaWFstore` с закреплённым тегом или хешем коммита в `idf_component.yml` приложения и добавьте компонент в `REQUIRES` в `CMakeLists.txt`.
- **Нативный CMake:** подключите каталог компонента через `EXTRA_COMPONENT_DIRS` или закреплённую ревизию, используя только один способ интеграции в рамках одной сборки.
- **Зависимости SDK:** `CMakeLists.txt` запрашивает `esp_wifi`, `esp_event`, `esp_netif`, `esp_timer`, а при `NAWFSTORE_WITH_NVS=ON` — также `nvs_flash`.

## Интеграция в PlatformIO (`framework = espidf`)

`library.json` настраивает сборку для PlatformIO (`src/core/`, `ports/esp_idf/`, `adapters/console/`, `-std=gnu++20`).

- Добавьте `NaWFstore` в `lib_deps` с закреплённой версией или хешем Git-коммита (для локальной проверки без изменения версионируемых манифестов допускается `symlink://` с абсолютным путём к локальной копии).
- Зарегистрируйте зависимости ESP-IDF SDK (`esp_wifi`, `esp_event`, `esp_netif`, `esp_timer`, `nvs_flash`) в компоненте приложения.
- Передавайте одинаковые определения препроцессора `NAWFSTORE_*` как библиотеке, так и потребителю, чтобы совпадали проверки `static_assert` и поведение заголовков.

## Параметры сборки

| Параметр | Значение по умолчанию | Назначение |
|---|---|---|
| `NAWFSTORE_MAX_PROFILES` | `5` (допустимо `1..8`) | Ограничение на добавление новых профилей; чтение, редактирование и удаление до `8` существующих профилей сохраняются |
| `NAWFSTORE_WITH_NVS` | `ON` / `1` | Собирает `NvsProfileStore` (`ports/esp_idf/nvs_store.cpp`) и подключает `nvs_flash` |
| `NAWFSTORE_WITH_CONSOLE` | `ON` / `1` | Собирает переносимый консольный адаптер (`adapters/console/console.cpp`) |
| `NAWFSTORE_WITH_SOFTAP` | `ON` / `1` | Включает поддержку временной точки доступа (`Manager::start_ap` и `EspIdfWifiDriver::start_ap`) |
| `NAWFSTORE_WITH_BOOTSTRAP` | `ON` / `1` | Использует переданный `bootstrap` в `Manager::initialize()` при отсутствии записей в NVS |
| `NAWFSTORE_WITH_WEB` | `ON` / `1` | Флаг совместимости для прикладных веб-адаптеров (самого веб-кода в библиотеке нет) |

## Порядок подключения в прошивке

1. Инициализируйте NVS (`nvs_flash_init`) и цикл событий по умолчанию (`esp_event_loop_create_default`) в приложении.
2. Создайте `NvsProfileStore`, `EspIdfWifiDriver` и `EspClock`; вызовите `EspIdfWifiDriver::initialize(error)`.
3. Создайте `Manager` с нужной политикой `StartupPolicy` (`application` или `stored`) и при необходимости `ConnectionTiming`, затем вызовите `Manager::initialize(bootstrap, error)`.
4. Регулярно вызывайте `Manager::poll()` из единственной задачи-владельца.
5. Для проверки наличия IP читайте `status().driver.connected`; в логи и удалённую диагностику передавайте только снимки без паролей.

## Переносимый консольный адаптер

При включённом `NAWFSTORE_WITH_CONSOLE` передавайте входящие символы из терминала в `NaWFstore::Console::feed(char)`:

- Поддерживает `\r\n`, `\r`, `\n`, забой (`\b` / `127`) и строки длиной до 256 символов.
- Реагирует только на строки, начинающиеся со слова `wifi`.
- Команды `wifi add` и `wifi edit <id>` запускают пошаговый запрос (`SSID:`, затем скрытый ввод пароля) и вызывают `Handler` с аргументами `{"put", id, ssid, password}`, сразу затирая буферы пароля нулями в памяти.
- Остальные команды `wifi <подкоманда> ...` передаются в `Handler` напрямую без префикса `wifi`.

## Модульные тесты на хосте (CMake / CTest)

Каталог `tests/` содержит автономные C++20-тесты (`core`, `single_profile`, `nvs`, `console`) с заглушками заголовков ESP-IDF в `tests/fakes/`:

```powershell
cmake -S tests -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Каталог `/build/` исключён в `.gitignore`; для чистоты рабочего дерева можно также указывать внешний каталог сборки за пределами репозитория.
