# `material_database.json` — поля и значения

Каталог **профилей филамента** для UI принтера Creality и слайсера (формат близок к экспорту **Bambu Studio / Orca Slicer**: `inherits`, `kvParam`, плейсхолдеры в G-code). Файл может приходить с **обёрткой API** (`code`, `msg`, `reqId`).

Источник примера: `example/json/material_database.json` (несколько десятков материалов в `result.list`).

Общие принципы калибровки (PA, макс. объёмная скорость и порядок тестов) см. в [OrcaSlicer Wiki — Calibration](https://www.orcaslicer.com/wiki/calibration/Calibration) и [Volumetric speed](https://www.orcaslicer.com/wiki/calibration/volumetric-speed-calib).

---

## Корень ответа API

| Поле | Тип | Описание |
|------|-----|----------|
| `code` | number | Код ответа (`0` — успех). |
| `msg` | string | Текст статуса (`ok`). |
| `reqId` | string | Идентификатор запроса к облаку/API. |
| `result` | object | Полезная нагрузка. |
| `result.list` | array | Список материалов. |

---

## Элемент `result.list[]`

| Поле | Описание |
|------|----------|
| `engineVersion` | Версия движка профилей (например `3.0.0`). |
| `printerIntName` | Внутреннее имя семейства принтера (например `F008`). |
| `nozzleDiameter` | Массив допустимых диаметров сопла, строки (`"0.4"`). |
| `kvParam` | Словарь **параметров слайсера** для этого материала (температуры, вентиляторы, ретракты, G-code …). |
| `base` | Краткие **базовые** свойства материала для списков и фильтров. |

---

## Объект `base`

| Поле | Описание |
|------|----------|
| `id` | Уникальный ID типа в каталоге (часто 5 цифр; для RFID используется `filamentId = "1" + id` без ведущих нулей по правилам прошивки). |
| `brand` | Бренд. |
| `name` | Название профиля. |
| `meterialType` | Тип материала (**опечатка** в формате: `material` → `meterial`). |
| `colors` | Массив цветов `#RRGGBB`. |
| `density` | Плотность, г/см³. |
| `diameter` | Диаметр прутка, мм (строка). |
| `costPerMeter` | Стоимость за метр (часто 0, если не задано). |
| `weightPerMeter` | Вес на метр (часто 0). |
| `rank` | Сортировка/приоритет в списке. |
| `minTemp`, `maxTemp` | Рекомендуемый диапазон температуры сопла, °C. |
| `isSoluble` | Растворимый поддерживающий материал или нет. |
| `isSupport` | Профиль поддержки или нет. |
| `shrinkageRate` | Усадка (условные единицы или %, зависит от прошивки). |
| `softeningTemp` | Температура размягчения. |
| `dryingTemp` | Рекомендуемая температура сушки. |
| `dryingTime` | Время сушки. |

---

## Объект `kvParam` (все ключи из `example/json`)

Значения часто **строки** (`"0"`/`"1"`, числа в кавычках); `nil` — параметр не задан / по умолчанию слайсера.

| Ключ | Перевод / смысл |
|------|-----------------|
| `activate_air_filtration` | Включить фильтрацию воздуха в камере. |
| `activate_chamber_layer` | С какого слоя активировать режим камеры (число слоёв). |
| `activate_chamber_temp_control` | Управление температурой камеры. |
| `additional_cooling_fan_speed` | Скорость дополнительного вентилятора охлаждения, %. |
| `chamber_temperature` | Целевая температура камеры, °C. |
| `close_fan_the_first_x_layers` | Выключить/ограничить обдув первые N слоёв. |
| `compatible_printers` | Список совместимых принтеров (текст). |
| `compatible_printers_condition` | Условия совместимости с принтерами. |
| `compatible_prints` | Совместимые профили печати. |
| `compatible_prints_condition` | Условия для профилей печати. |
| `complete_print_exhaust_fan_speed` | Скорость вытяжного вентилятора после печати, %. |
| `cool_cds_fan_start_at_height` | Высота начала работы CDS-вентилятора охлаждения, мм. |
| `cool_plate_temp` | Температура **холодного** стола (пластина «Cool»), °C. |
| `cool_plate_temp_initial_layer` | То же для первого слоя. |
| `cool_special_cds_fan_speed` | Спец. скорость CDS-вентилятора в режиме Cool, %. |
| `customized_plate_temp` | Пользовательская температура стола, °C. |
| `customized_plate_temp_initial_layer` | То же для первого слоя. |
| `default_filament_colour` | Цвет по умолчанию (строка, может быть `""`). |
| `dont_slow_down_outer_wall` | Не замедлять внешний периметр при охлаждении (0/1). |
| `during_print_exhaust_fan_speed` | Скорость вытяжки **во время** печати, %. |
| `enable_overhang_bridge_fan` | Усиленный обдув нависаний/мостов. |
| `enable_pressure_advance` | Включить **Pressure Advance** (компенсация давления в хотэнде). |
| `enable_special_area_additional_cooling_fan` | Доп. обдув в особых зонах. |
| `eng_plate_temp` | Температура стола **Engineering** (инженерная пластина), °C. |
| `eng_plate_temp_initial_layer` | То же, первый слой. |
| `epoxy_resin_plate_temp` | Температура для эпоксидной/спец. пластины. |
| `epoxy_resin_plate_temp_initial_layer` | То же, первый слой. |
| `fan_cooling_layer_time` | Порог времени слоя для срабатывания логики охлаждения (сек или % — как в слайсере). |
| `fan_max_speed` | Максимальная скорость вентилятора модели, %. |
| `fan_min_speed` | Минимальная скорость вентилятора модели, %. |
| `filament_cooling_final_speed` | Финальная скорость «прохлаждения» экструдера при охлаждении. |
| `filament_cooling_initial_speed` | Начальная скорость того же процесса. |
| `filament_cooling_moves` | Число ходов охлаждения. |
| `filament_cost` | Условная стоимость филамента (единицы каталога). |
| `filament_density` | Плотность в параметрах слайсера (дублирует/уточняет `base.density`). |
| `filament_deretraction_speed` | Скорость **деретракта** (возврат пластика), `nil` — по умолчанию. |
| `filament_diameter` | Диаметр прутка, мм. |
| `filament_end_gcode` | G-code **конца** использования филамента. |
| `filament_flow_ratio` | **Коэффициент потока** (flow), доля от 1. |
| `filament_is_support` | Этот профиль — поддержка (0/1). |
| `filament_load_time` | Время загрузки филамента в хотэнд. |
| `filament_loading_speed` | Скорость подачи при загрузке. |
| `filament_loading_speed_start` | Начальная скорость загрузки. |
| `filament_max_volumetric_speed` | **Макс. объёмная скорость** (мм³/s) — лимит потока; при превышении возможна недоэкструзия ([калибровка](https://www.orcaslicer.com/wiki/calibration/volumetric-speed-calib)). |
| `filament_minimal_purge_on_wipe_tower` | Мин. продувка на башне протирки, мм³. |
| `filament_multitool_ramming` | Режим ramming для мультитула. |
| `filament_multitool_ramming_flow` | Поток ramming. |
| `filament_multitool_ramming_volume` | Объём ramming. |
| `filament_notes` | Текстовые заметки. |
| `filament_ramming_parameters` | Параметры ramming (строка с числами). |
| `filament_retract_before_wipe` | Ретракт перед протиркой. |
| `filament_retract_lift_above` | Подъём Z при ретракте выше заданной высоты. |
| `filament_retract_lift_below` | Подъём Z ниже заданной высоты. |
| `filament_retract_lift_enforce` | Принудительный Z-hop при ретракте. |
| `filament_retract_restart_extra` | Доп. выдавливание после ретракта. |
| `filament_retract_when_changing_layer` | Ретракт при смене слоя. |
| `filament_retraction_length` | **Длина ретракта**, мм. |
| `filament_retraction_minimum_travel` | Мин. перемещение для ретракта. |
| `filament_retraction_speed` | **Скорость ретракта**, мм/s. |
| `filament_shrink` | Усадка пластика (часто `"100%"`). |
| `filament_shrinkage_compensation_z` | Компенсация усадки по оси Z, %. |
| `filament_soluble` | Растворимый материал (0/1). |
| `filament_start_gcode` | G-code **начала** использования филамента (плейсхолдеры температур, координат). |
| `filament_toolchange_delay` | Задержка после смены инструмента, с. |
| `filament_type` | Тип филамента (PLA, ABS …) — строка для слайсера. |
| `filament_unload_time` | Время выгрузки. |
| `filament_unloading_speed` | Скорость выгрузки. |
| `filament_unloading_speed_start` | Начальная скорость выгрузки. |
| `filament_vendor` | Производитель (строка). |
| `filament_wipe` | Протирка сопла (вкл/параметр). |
| `filament_wipe_distance` | Дистанция протирки. |
| `filament_z_hop` | Подъём по Z при ретракте (высота). |
| `filament_z_hop_types` | Типы/режимы Z-hop. |
| `full_fan_speed_layer` | Слой, с которого вентилятор на 100%. |
| `hot_plate_temp` | Температура **горячего** стола (Hot plate), °C. |
| `hot_plate_temp_initial_layer` | То же, первый слой. |
| `inherits` | Имя **базового** профиля слайсера (например `fdm_filament_abs`). |
| `material_flow_dependent_temperature` | Температура зависит от потока (0/1). |
| `material_flow_temp_graph` | График «поток–температура» (строка/JSON-массив в тексте). |
| `nozzle_temperature` | **Температура сопла** основная, °C. |
| `nozzle_temperature_initial_layer` | Температура сопла **первого слоя**, °C. |
| `nozzle_temperature_range_high` | Верхняя граница допустимой температуры сопла. |
| `nozzle_temperature_range_low` | Нижняя граница. |
| `overhang_fan_speed` | Обдув на нависаниях, %. |
| `overhang_fan_threshold` | Порог угла нависания для усиленного обдува. |
| `pressure_advance` | **Pressure advance** (линейный коэффициент, часто K в Marlin/Klipper; калибровка: [Orca — PA](https://www.orcaslicer.com/wiki/material_settings/filament/material_flow_ratio_and_pressure_advance)). |
| `reduce_fan_stop_start_freq` | Снизить частоту старт/стоп вентилятора. |
| `required_nozzle_HRC` | Требуемая твёрдость сопла по шкале HRC. |
| `slow_down_for_layer_cooling` | Замедлять печать из-за охлаждения слоя. |
| `slow_down_layer_time` | Порог времени слоя для замедления, с. |
| `slow_down_min_speed` | Мин. скорость при замедлении, мм/s. |
| `support_material_interface_fan_speed` | Обдув интерфейса поддержки (−1 — авто/выкл). |
| `temperature_vitrification` | **Температура стеклования** (витрификации), °C. |
| `textured_plate_temp` | Температура **текстурированной** пластины, °C. |
| `textured_plate_temp_initial_layer` | То же, первый слой. |

---

## Примечания

- Значения **`nil`** в JSON — не число 0, а «не задано» в терминах слайсера (как в экспорте Bambu/Orca).
- Реальное число ключей в вашем файле может **слегка отличаться** между материалами (объединённый список из примера — **95** уникальных ключей в `kvParam`).
- Для привязки к RFID используется в первую очередь **`base.id`** и тип/цвет из UI; числовые поля `kvParam` задают поведение при нарезке на принтере.
