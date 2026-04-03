---
name: K2-RFID fork integration
overview: Разместить ваш форк ESP32-sveltekit (ветка AsyncWebServer) в каталоге внутри K2-RFID, перенести туда логику Spool_ID (RFID, AES, matdb, API), добавить новый UI в interface/ и связать сборку с существующими артефактами (`docs/material_database.json`).
todos:
  - id: layout-clone
    content: Создать каталог (например firmware/esp32-spool), клонировать форк PhysicHTTP-to-AsynWebserver; submodule или инструкция remote; проверить pio run
    status: pending
  - id: port-cpp
    content: Перенести AES, MFRC522, matdb; вынести логику Spool_ID.ino в сервисы; mutex на RC522
    status: pending
  - id: async-routes
    content: "Подключить REST в AsyncWebServer форка: material DB, spool payload, конфиг/LittleFS"
    status: pending
  - id: interface-ui
    content: Добавить страницы SvelteKit и вызовы API
    status: pending
  - id: build-docs
    content: Partitions/LittleFS, скрипт matdb из docs/; обновить корневой README про прошивку
    status: pending
isProject: false
---

# План интеграции K2-RFID в форк в каталоге проекта

## Цель

Собрать **единый репозиторий K2-RFID**, в котором:

- Исторический код (**Arduino/**, **Windows/**, **docs/**) остаётся источником правды по формату меток и БД.
- **Прошивка на ESP32** живёт в **отдельном каталоге** внутри того же репо — ваш форк **[ESP32-sveltekit](https://github.com/thedemoncat/ESP32-sveltekit)** на ветке `**PhysicHTTP-to-AsynWebserver`** (или ваш remote с тем же содержимым), с **ESPAsyncWebServer**, без переноса `[Arduino/ESP32/Spool_ID/src/WWW/html.h](Arduino/ESP32/Spool_ID/src/WWW/html.h)`.

Форк в workspace сейчас **отсутствует** (нет `platformio.ini`) — первый шаг — **добавить его в дерево проекта**.

## Рекомендуемая структура каталогов

Разместить форк как подпроект (имя на ваш выбор, пример):

```text
K2-RFID/
  Arduino/ ...                    # оставить как эталон / другие платы
  docs/
    material_database.json        # источник для встраивания matdb
  firmware/
    esp32-spool/                  # клон/подмодуль форка
      platformio.ini
      src/
      interface/
      lib/
```

**Альтернатива:** `esp32-sveltekit/` в корне — если не хотите вложенность `firmware/`.

**Git:** либо **submodule** (`git submodule add <url> firmware/esp32-spool`), либо **встроенная копия** с отдельным remote — зафиксировать в корневом README, откуда тянуть обновления upstream/theelims.

## Что переносить из K2-RFID в форк


| Источник                                                                         | Назначение в форке                                                                                                                                               |
| -------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `[Arduino/ESP32/Spool_ID/Spool_ID.ino](Arduino/ESP32/Spool_ID/Spool_ID.ino)`     | Разбор на `main`/сервисы: `loop` MFRC522, `createKey`, `GetMaterialLength`, сбор `spoolData`                                                                     |
| `[Arduino/ESP32/Spool_ID/src/AES/](Arduino/ESP32/Spool_ID/src/AES/)`             | Как есть в `src/` или `lib/`                                                                                                                                     |
| `[Arduino/ESP32/Spool_ID/src/MFRC522/](Arduino/ESP32/Spool_ID/src/MFRC522/)`     | Минимум `MFRC522.cpp/.h` + вспомогательные заголовки (без `MFRC522Extended`, если не используется)                                                               |
| `[Arduino/ESP32/Spool_ID/src/DB/matdb.h](Arduino/ESP32/Spool_ID/src/DB/matdb.h)` | Встроенная gzip-БД; перегенерация из `[docs/material_database.json](docs/material_database.json)` — скрипт в `firmware/esp32-spool/scripts/` или в корне `docs/` |
| **Не переносить**                                                                | `html.h` — UI только в `**interface/`** (SvelteKit)                                                                                                              |


Сверка с **Windows** (`[MainForm.WriteSpoolData](Windows/CFS-RFID/MainForm.cs)`, `[Utils.CipherData](Windows/CFS-RFID/Utils.cs)`) — для согласования 96-символьной строки и AES, если нужен паритет с ПК.

## Интеграция в бэкенд форка (AsyncWebServer)

1. Изучить в клоне форка, где создаётся **AsyncWebServer** и регистрируются маршруты (`src/`, `lib/framework/`).
2. Добавить сервис **Spool / RFID** (отдельные `.cpp/.h`): инициализация SPI, RC522, LittleFS (`config.ini`, `spool.ini`).
3. Зарегистрировать REST-эндпоинты, эквивалентные по смыслу старому API: отдача material database (из PROGMEM или `/matdb.gz`), приём параметров катушки (JSON), при необходимости загрузка БД/OTA — опереться на уже существующие механизмы форка.
4. `**loop()`** или отдельная задача FreeRTOS: запись на метку; при конкуренции с HTTP — **mutex** на RC522/SPI.

## Интеграция фронтенда

1. В `interface/` добавить маршруты/страницы: выбор материала (из JSON), цвет, вес, кнопка «записать», статус.
2. `fetch` к вашим REST-путям на устройстве; базовый URL — как у остальных страниц форка (часто относительный `/`).

## Сборка и flash

1. Настроить `platformio.ini`: плата, **partitions** (учесть размер прошивки + `matdb.h` + LittleFS), `board_build.filesystem = littlefs` при необходимости.
2. Убедиться, что пайплайн **сборки SvelteKit → gzip → embed** из шаблона выполняется (`pio run` из каталога форка).
3. Документировать в корневом `[README.md](README.md)` раздел **«ESP32 прошивка (форк)»**: путь к каталогу, команды `pio run -t upload`, пины (см. `[Arduino/ESP32/README.md](Arduino/ESP32/README.md)`).

## Документация и лицензии

- В корневом README кратко описать связь: **K2-RFID** = спецификация + утилиты; **firmware/esp32-spool** = прошивка на базе ESP32-sveltekit (LGPL бэкенд шаблона + ваш код).
- При submodule — не смешивать лицензии в одном файле без явных заголовков в подкаталоге.

## Порядок выполнения (кратко)

1. Создать `firmware/esp32-spool` (или выбранное имя), клонировать форк, ветка `PhysicHTTP-to-AsynWebserver`, проверить чистую сборку.
2. Скопировать/подключить AES, MFRC522, сгенерировать/скопировать `matdb.h`.
3. Реализовать RFID + REST в стиле форка.
4. Реализовать UI в `interface/`.
5. Протестировать на железе: чтение/запись MIFARE, выдача JSON БД.
6. Обновить корневой README и при необходимости `.gitmodules`.

```mermaid
flowchart LR
  subgraph k2 [K2-RFID repo]
    docs[docs/material_database.json]
    arduino[Arduino/ESP32 эталон]
    fw[firmware/esp32-spool форк]
  end
  docs -->|embed script| matdb[matdb.h]
  arduino -->|логика порта| fw
  matdb --> fw
```



