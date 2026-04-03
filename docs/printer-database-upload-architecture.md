# Архитектура: выгрузка базы материалов на принтер и перезагрузка

В репозитории `K2-RFID_source` заложены **два независимых сценария**, которые на первый взгляд похожи («залить `material_database.json` и перезагрузить»), но отличаются **целевым устройством** и **транспортом**.

| Сценарий | Клиент | Цель | Транспорт | Что перезагружается |
|----------|--------|------|-----------|---------------------|
| **A. CFS-RFID (Windows)** | Утилита `CFS-RFID` | **Принтер Creality** (Linux на плате) | SSH/SCP (`root`, порт 22) | Принтер: команда `reboot` по SSH |
| **B. Spool_ID (Arduino)** | Браузер → веб-страница ESP | **Модуль Spool_ID** (ESP8266/ESP32/Pico) | HTTP POST на сам ESP | **ESP**: `ESP.restart()` после записи файла |

Ниже — детали по исходникам.

---

## Сценарий A: Windows `CFS-RFID` → принтер Creality

### Расположение кода

- Форма загрузки: `K2-RFID_source/Windows/CFS-RFID/UploadForm.cs` (`BtnUpload_Click`).
- Сеть и файлы: `K2-RFID_source/Windows/CFS-RFID/Utils.cs` — `SetJsonDB`, `SendSShCommand`, `SaveMatOption`, `ResetJsonDB`, `GetPrinterVersion`, `GetJsonDB`.

### Локальный источник JSON

Файлы лежат рядом с приложением:

```text
<каталог CFS-RFID>\material_database\<тип_принтера>.json
```

Имя файла соответствует выбранной модели (например `k2.json`, `k1.json`). Содержимое — тот же формат API Creality с полем `result.version` в JSON (версия синхронизируется перед выгрузкой).

### Версия базы перед выгрузкой

Перед SCP вызывается `SetDatabaseVersion` (`MatDb.cs`):

- Если включён **«prevent»** (чекбокс): в локальный JSON пишется заранее заданная версия (`Resources.verPrevent`).
- Иначе: с принтера по SCP скачивается текущий `material_database.json`, из `result.version` читается версия (`GetPrinterVersion`), и эта строка записывается в **локальный** файл — чтобы выгружаемый файл согласовывался с политикой версий принтера.

### Запись на принтер (SCP)

`SetJsonDB(psw, host, pType)`:

- Подключение **SCP** к `host:22`, пользователь **`root`**, пароль из формы (для разных линейок в форме подставляются дефолты из ресурсов: K1, K2, HI и т.д.).
- Поток байт из локального `GetDBfile(pType)` загружается в файл на принтере:

| Модель (условие) | Путь на принтере |
|------------------|------------------|
| Обычно (K2 и др.) | `/mnt/UDISK/creality/userdata/box/material_database.json` |
| Имя типа содержит `k1` | `/usr/data/creality/userdata/box/material_database.json` |

Перегрузки на этом шаге ещё нет — только запись файла.

### Особенность K1: `material_option.json`

Если выбранный тип принтера — **`k1`** (сравнение `SelectedPrinter.Equals("k1")` в `UploadForm.cs`), после `SetJsonDB` вызывается **`SaveMatOption`** (`Utils.cs`):

- Из того же JSON строится упрощённая структура **бренд → тип материала → имена профилей** и заливается вторым файлом:

  `.../userdata/box/material_option.json`

- Затем, если включена перезагрузка, выполняется **`SendSShCommand(..., "reboot")`**.

Для **не-K1** после успешного `SetJsonDB` при включённом чекбоксе перезагрузки сразу вызывается **`SendSShCommand(..., "reboot")`** без `material_option.json`.

### SSH-команда перезагрузки

`SendSShCommand` использует **SSH.NET** (`SshClient`): подключение к `root@<IP>`, выполнение строки команды (например `reboot`), таймауты порядка 5 с.

### Режим «Reset»

При включённом **Reset** (`chkReset`): **`ResetJsonDB`** — подготовка данных из облака/шаблона (`GetJsonDB` с параметрами типа сопла), запись на принтер через `SetJsonDB`, опционально сохранение локальной копии, затем **`reboot`** по SSH.

---

## Сценарий B: веб-интерфейс Spool_ID → ESP (не принтер)

### Расположение кода

- Обработчик: `K2-RFID_source/Arduino/*/Spool_ID/Spool_ID.ino` — маршрут `POST /updatedb.html`.
- UI: `Spool_ID/src/WWW/html.h` — функции `uploadDb`, `uploadDbFromPrinter`, gzip в браузере.

### Поток загрузки на ESP

1. Клиент **сжимает** тело (gzip) в JavaScript и отправляет **multipart** с полем `dbfile`, имя файла должно быть ровно **`material_database.json`**.
2. **`handleDbUpdate`** в `Spool_ID.ino` пишет байты в **`/matdb.gz`** на LittleFS (старый файл удаляется).
3. В конце загрузки выставляется сообщение `upMsg` («Database update complete, Rebooting»).
4. Обработчик `HTTP_POST` для `/updatedb.html` **сначала** отправляет ответ 200 с текстом `upMsg`, затем **`delay(1000)`** и **`ESP.restart()`**.

То есть **перезагружается модуль ESP** с программатором RFID, чтобы подхватить новый каталог из `/matdb.gz`; **принтер Creality здесь не участвует**.

### Источник данных: файл с ПК или с принтера

- **Локальный файл** (`uploadDb`): пользователь выбирает `material_database.json` с диска → gzip → POST на ESP.
- **С принтера** (`uploadDbFromPrinter`): браузер делает **GET** `http://<printer_host>/downloads/defData/material_database.json` (HTTP к **принтеру**), затем те же байты gzip и POST на **ESP Spool_ID**. Запрос к принтеру идёт **из браузера** пользователя (нужен доступ к IP принтера и корректный эндпоинт прошивки принтера).

---

## Сводная схема (оба сценария)

```mermaid
flowchart TB
    subgraph win["CFS-RFID Windows"]
        L[material_database/*.json]
        V[result.version]
        SCP[SCP upload]
        SSH[SSH reboot]
        L --> V
        V --> SCP
        SCP --> P1[Принтер: material_database.json]
        SSH --> R1[Принтер перезагрузка]
    end

    subgraph esp["Spool_ID Arduino"]
        B[Браузер gzip]
        POST[POST /updatedb.html]
        FS[LittleFS /matdb.gz]
        RST[ESP.restart]
        B --> POST
        POST --> FS
        FS --> RST
    end

    P1 -.->|опционально источник для| B
```

---

## Связь с прошивкой `k2-rfid` (ESP32 SvelteKit)

Текущий форк **k2-rfid** реализует логику **сценария B** в упрощённом виде:

- Каталог отдаётся из **PROGMEM** (`matdb.h`) или с `/matdb.gz` без отдельного POST `/updatedb.html` в стиле Arduino (обновление БД на устройстве — отдельная задача; для пересборки см. `scripts/embed_matdb.py`).

Прямая выгрузка на **принтер по SSH/SCP**, как в **CFS-RFID**, в репозитории **k2-rfid** **не входит** в прошивку; это отдельное приложение на ПК.

---

## Источники в коде (быстрый указатель)

| Компонент | Файл |
|-----------|------|
| UI загрузки, перезагрузка, K1 | `K2-RFID_source/Windows/CFS-RFID/UploadForm.cs` |
| SCP/SSH, пути, `SaveMatOption`, `ResetJsonDB` | `K2-RFID_source/Windows/CFS-RFID/Utils.cs` |
| Версия в локальном JSON | `K2-RFID_source/Windows/CFS-RFID/MatDb.cs` — `SetVersion` / `GetVersion` |
| POST `/updatedb.html`, перезапуск ESP | `K2-RFID_source/Arduino/ESP32/Spool_ID/Spool_ID.ino` (аналогично ESP8266, Pico_W) |
| JS: gzip, загрузка с принтера | `K2-RFID_source/Arduino/ESP32/Spool_ID/src/WWW/html.h` |
