# Архитектура и жизненный цикл NaWFstore

[English](readme_architecture.md) · [Оглавление документации](README.ru.md)

NaWFstore разделяет управление профилями Wi-Fi, планировщик переподключений и таймеры сеансов (переносимое ядро на C++20) и платформенные порты ESP-IDF (NVS, Wi-Fi, таймер) с адаптерами ввода.

## Схема слоёв

```mermaid
flowchart TB
    App["Прикладная прошивка (UI, HTTP, цикл задачи, первичная настройка)"] --> Mgr["Manager (include/NaWFstore/NaWFstore.hpp, src/core/manager.cpp)"]
    App --> Con["Консольный адаптер (adapters/console/console.cpp)"]
    Con --> App
    Mgr --> StoreIf["Интерфейс IProfileStore"]
    Mgr --> WifiIf["Интерфейс IWifiDriver"]
    Mgr --> ClockIf["Интерфейс IClock"]
    StoreIf --> Nvs["NvsProfileStore (ports/esp_idf/nvs_store.cpp)"]
    Nvs --> Nwf1["Бинарный кодек NWF1 (include/NaWFstore/detail/Nwf1.hpp)"]
    WifiIf --> Driver["EspIdfWifiDriver (ports/esp_idf/wifi_driver.cpp)"]
    ClockIf --> Clock["EspClock (esp_timer)"]
```

- **Переносимое ядро (`include/NaWFstore/NaWFstore.hpp`, `src/core/manager.cpp`):** опирается только на стандартную библиотеку C++20 и переданные извне интерфейсы `IProfileStore`, `IWifiDriver` и `IClock`. Не содержит кода ESP-IDF, RTOS, HTTP или дисплея.
- **Порты ESP-IDF (`ports/esp_idf/`):** `NvsProfileStore` хранит записи `NWF1` в NVS; `EspIdfWifiDriver` и `EspClock` оборачивают `esp_wifi`, `esp_netif`, `esp_event` и `esp_timer`.
- **Консольный адаптер (`adapters/console/console.cpp`):** независимый от транспорта посимвольный разборщик (`Console::feed`) со скрытым запросом пароля и затиранием буферов; ввод-вывод UART/USB и выполнение команд обеспечивает вызывающий код.

## Модель одного владельца и потокобезопасность

- `Manager` рассчитан на **единственного владельца**: приложение должно сериализовать все вызовы `Manager` (`initialize`, `put_profile`, `remove_profile`, `set_startup`, `enable`, `disable`, `connect`, `start_ap`, `stop_ap`, `poll`, `status`, `config`) в одной задаче и передавать в другие задачи только копию `Status`.
- `EspIdfWifiDriver` защищает `DriverStatus` и `expected_ssid_` внутренним `std::mutex` при обработке событий `WIFI_EVENT` / `IP_EVENT` и в `snapshot()`.
- Конфигурация станции использует `WIFI_STORAGE_RAM` и `WIFI_PS_NONE`; учётные данные не записываются во внутренние ключи Wi-Fi NVS самой ESP-IDF.
- Событие `IP_EVENT_STA_GOT_IP` выставляет `DriverStatus::connected = true` только при активном `station_started` и совпадении SSID ассоциированной точки доступа (`esp_wifi_sta_get_ap_info`) с `expected_ssid_`.

## Политики запуска (`StartupPolicy`)

| Политика | Поведение при `initialize()` | Поведение `set_startup()` | Изменение профилей (`put_profile` / `remove_profile`) |
|---|---|---|---|
| `StartupPolicy::application` *(по умолчанию)* | Применяет `bootstrap.startup_enabled` и `bootstrap.startup_window_seconds` только в ОЗУ | Обновляет только состояние в ОЗУ, не трогая NVS | Сохраняет исходные поля запуска NWF1 в хранилище нетронутыми |
| `StartupPolicy::stored` | Загружает параметры запуска из хранилища (либо инициализирует из `bootstrap` при отсутствии) | Записывает новые параметры запуска в хранилище до обновления ОЗУ | Сохраняет текущие `startup_enabled` и `startup_window_seconds` вместе с профилями |

Когда на одной плате сосуществуют несколько прошивок (например, `NaDash` с `StartupPolicy::stored` и `NaFlexDeck` со своей политикой без таймера через `StartupPolicy::application`), режим `StartupPolicy::application` позволяет редактировать профили Wi-Fi без перезаписи стартовых флагов другой прошивки.

## Планировщик попыток и таймеры сеансов

- **Приоритет сетей:** включённые профили сортируются по убыванию `priority` через `std::stable_sort` (при равном приоритете сохраняется исходный порядок).
- **Удержание связи:** при установленном соединении (`DriverStatus::connected == true`) `poll()` удерживает текущую связь и не переключается на другие сети.
- **Тайминги по умолчанию (`ConnectionTiming`):**
  - `attempt_ms`: `20000` мс на одну попытку подключения
  - `next_profile_ms`: `250` мс пауза перед следующим включённым профилем
  - `retry_cycle_ms`: `15000` мс пауза после завершения полного круга по профилям
- **Таймер станции:** `enable(0)` включает STA бессрочно (`remaining_seconds == 0` при включённом состоянии). `enable(1..86400)` задаёт срок работы сеанса; по истечении вызывается `disable()`, отключающий и STA, и SoftAP.
- **Таймер SoftAP:** `start_ap(ApConfig)` (`NAWFSTORE_WITH_SOFTAP`) проверяет непустой `ssid` (`<= 32` байт), WPA2-PSK пароль (`8..63` байт), `seconds <= 86400` (по умолчанию `300`), использует `max_connection = 4`, `channel = 1` и ведёт отдельный таймер `ap_deadline_`.
- **Изменение профилей на лету:** `put_profile()` не разрывает рабочее соединение и запускает немедленную попытку на ближайшем `poll()`, если Wi-Fi включён, связи нет и попытка не идёт. `remove_profile()` для `current_profile` сразу вызывает отключение и ставит повторную попытку.
