---
name: Rename template k2-rfid
overview: "Дополнить план интеграции форка явным этапом ребрендинга шаблона ESP32-sveltekit на имя продукта **k2-rfid**: сборка, заводские настройки Wi‑Fi/MQTT и веб-интерфейс, без обязательного переименования C++ API форка."
todos:
  - id: edit-fork-integration-plan
    content: Добавить в esp32-fork-integration.md раздел «Ребрендинг», шаг в порядке выполнения и пункт чеклиста
    status: completed
  - id: optional-readme-plans
    content: При необходимости обновить .cursor/plans/README.md одной строкой про ребрендинг
    status: completed
  - id: implement-rename
    content: "После утверждения плана: правки platformio.ini, factory_settings.ini, interface (+ MQTT header при дублировании), npm в interface/ для lockfile"
    status: completed
isProject: false
---

# Переименование шаблона на k2-rfid (дополнение к плану)

## Контекст

В корне репозитория уже лежит скопированный форк (шаблон): в `[platformio.ini](platformio.ini)` и связанных файлах всё ещё указаны имена **ESP32 Sveltekit Template** / **ESP32-Sveltekit**. Их нужно согласовать с продуктом **k2-rfid**, как требует `[.cursor/plans/esp32-fork-integration.md](.cursor/plans/esp32-fork-integration.md)` после добавления этого шага.

## Границы объёма

- **Входит:** пользовательские идентификаторы шаблона — имя приложения в прошивке, описание PlatformIO, точка доступа по умолчанию, MQTT-топики по умолчанию, `package.json` / PWA manifest / приветственный текст во `[interface/](interface/)`.
- **По желанию позже:** массовое переименование C++ классов (`ESP32SvelteKit`, переменные `esp32sveltekit`) и макросов (`ESP32SVELTEKIT_`*) — это ломает сходство с upstream и усложняет подтягивание обновлений форка; для «переименовать шаблон» обычно **не требуется**.

## Файлы и что менять


| Область                | Файл                                                                                                                   | Действие                                                                                                                                                                                                                                                                                                                                                                                                                          |
| ---------------------- | ---------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Сборка / имя бинарника | `[platformio.ini](platformio.ini)`                                                                                     | `description` → продуктовое описание; `-D APP_NAME=\"k2-rfid\"` (допустимые символы уже соблюдены в комментарии к макросу).                                                                                                                                                                                                                                                                                                       |
| Заводской AP и MQTT    | `[factory_settings.ini](factory_settings.ini)`                                                                         | Префикс `FACTORY_AP_SSID` (сейчас `ESP32-SvelteKit-...`) → например `k2-rfid-#{unique_id}` или `K2-RFID-#{unique_id}`; `FACTORY_MQTT_STATUS_TOPIC` — заменить префикс `esp32sveltekit/` на `k2-rfid/` (или согласованный вариант). При необходимости обновить дублирующий дефолт в `[src/LightMqttSettingsService.h](src/LightMqttSettingsService.h)` (`FACTORY_MQTT_STATUS_TOPIC`), если он не только из `factory_settings.ini`. |
| Фронтенд метаданные    | `[interface/package.json](interface/package.json)`, `[interface/static/manifest.json](interface/static/manifest.json)` | Поле `name` → `k2-rfid` (или отображаемое имя вроде `K2 RFID`, если предпочтительнее для UI).                                                                                                                                                                                                                                                                                                                                     |
| Стартовая страница     | `[interface/src/routes/+page.svelte](interface/src/routes/+page.svelte)`                                               | Заголовок/текст «Welcome to ESP32-SvelteKit» → формулировка под K2-RFID.                                                                                                                                                                                                                                                                                                                                                          |
| Lockfile               | `[interface/package-lock.json](interface/package-lock.json)`                                                           | После смены имени в `package.json` перегенерировать через `npm install` в `interface/`, чтобы имя в lock-файле совпало.                                                                                                                                                                                                                                                                                                           |


## Куда вписать в документации планов

1. В `[.cursor/plans/esp32-fork-integration.md](.cursor/plans/esp32-fork-integration.md)` добавить подраздел **«Ребрендинг шаблона (k2-rfid)»** с кратким списком файлов выше.
2. В раздел **«Порядок выполнения»** вставить шаг сразу после успешной чистой сборки форка (п. 1): *переименовать шаблон на k2-rfid по таблице, пересобрать `pio run` и `interface` build*.
3. В **«Чеклист (todos)»** добавить пункт: `- [ ] Ребрендинг: APP_NAME, factory_settings, interface manifest/package/+page; lockfile`.
4. При желании одной строкой обновить `[.cursor/plans/README.md](.cursor/plans/README.md)`, если там перечисляются только фазы без ребрендинга.

## Проверка после правок

- `pio run` из корня репозитория без ошибок.
- Быстрая проверка: в Serial / веб-интерфейсе отображается новое `APP_NAME`/заголовок, новый SSID точки доступа в режиме provisioning (если тестируете на железе).

