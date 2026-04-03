# План переноса Spool_ID в форк ESP32-sveltekit (AsyncWebServer)

> Дополнение к [esp32-fork-integration.md](./esp32-fork-integration.md). База: [thedemoncat/ESP32-sveltekit](https://github.com/thedemoncat/ESP32-sveltekit), ветка `PhysicHTTP-to-AsynWebserver`.

## База проекта

- Общая идея как у [upstream ESP32-sveltekit](https://github.com/theelims/ESP32-sveltekit): PlatformIO, SvelteKit в `interface/`, Wi‑Fi, OTA. Ориентир по документации: [theelims.github.io/ESP32-sveltekit](https://theelims.github.io/ESP32-sveltekit/).
- **Отличие ветки:** HTTP — **ESPAsyncWebServer** вместо PsychicHttp. Новые маршруты Spool_ID добавлять в паттернах форка (`AsyncWebServer`, `src/`, при необходимости `lib/framework/`).

**Веб из K2-RFID не переносить:** `Arduino/ESP32/Spool_ID/src/WWW/html.h` не копировать; UI — новые страницы в `interface/`.

## Исходная логика (C++)

- `Spool_ID.ino`: MFRC522, MIFARE, `createKey()`, AES, зуммер.
- `src/AES/`, `src/MFRC522/` (минимум без `MFRC522Extended`, если не используется).
- `src/DB/matdb.h`; регенерация из `docs/material_database.json`.
- LittleFS: `config.ini`, `spool.ini`, опционально `/matdb.gz` — логика `loadConfig`, `handleSpoolData`, `GetMaterialLength` в сервисах.

**Не переносить как есть:** `webServer.on(...)` из Arduino — заменить на маршруты **AsyncWebServer**.

## Архитектура

```mermaid
flowchart TB
  subgraph svelte [interface SvelteKit]
    Pages[Страницы материала и RFID]
  end
  subgraph fork [thedemoncat fork backend]
    AsyncHTTP[ESPAsyncWebServer REST]
    FS[LittleFS state]
    OTA[OTA из шаблона]
  end
  subgraph spool [Логика K2-RFID]
    RFID[MFRC522 plus AES loop]
    MatDB[matdb PROGMEM или FS]
  end
  Pages -->|fetch| AsyncHTTP
  AsyncHTTP --> FS
  AsyncHTTP --> MatDB
  loopTask[loop or task] --> RFID
  AsyncHTTP -->|spool payload| RFID
```

- **Wi‑Fi / OTA:** опираться на форк; дублировать SoftAP из `Spool_ID.ino` только при необходимости.
- **API:** JSON для UI — отдача material database, параметры катушки, при необходимости статус записи.

## Структура работ

1. Клонировать форк, ветка `PhysicHTTP-to-AsynWebserver`, `pio run` и сборка фронта; зафиксировать, где регистрируются роуты.
2. Подключить AES, MFRC522, `matdb.h` в `src/` или `lib/`.
3. Сервис RFID: `setup`, `loop` или отдельная задача; mutex на SPI/RC522 при конкуренции с HTTP.
4. Обработчики AsyncWebServer для материалов и конфигурации.
5. Страницы и вызовы API в `interface/`.
6. Проверить размер прошивки и partitions.

## Риски

- Старый `Spool_ID` использует `WebServer`; форк — **AsyncWebServer** — переносить логику данных, не вызовы старого API.
- Ветка форка может расходиться с upstream.
- Зафиксировать JSON вместо `application/x-www-form-urlencoded` из `handleSpoolData`.
- Лицензия бэкенда шаблона: LGPL-3.0.

## Исключено из переноса

- `html.h` и встроенный HTML/CSS/JS из K2-RFID.
- Прямое копирование маршрутов синхронного `WebServer` из скетча.

## Чеклист (todos)

- [x] Собрать форк в корне, маршруты в `SpoolRfidService` после `esp32sveltekit.begin()`
- [x] Запись метки: `SpoolRfidService` + задача на core 1 (MFRC522, AES, createKey)
- [x] matdb в PROGMEM + `/matdb.gz` на LittleFS; GET с gzip как в эталоне
- [x] JSON REST: spool payload, legacy-совместимый URL БД, конфиг в `/config.ini`
- [ ] Проверить partitions/размер прошивки под вашу плату; загрузка обновления БД через API (как в старом `updatedb`) — по желанию
- [x] Экран `/spool`: бренд, тип, вес, цвет, сохранение payload
