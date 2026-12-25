
# Vuesp Saihang BMS

Anenji 12.8 V 100 Ah LiFePO4 battery on ESP32-C3. Прошивка `7.0.1`, web `7.0.1`, `vuesp-components@7.0.3`.

## Документация

Подробное описание платы, распиновка, схема, протокол и ограничения — в [DOCS.md](./DOCS.md).

## Особенности

- UART 9600 8N1: RX GPIO5, TX GPIO6.
- Четыре ячейки, четыре NTC, ток, напряжение, ёмкость и SOC.
- ASCII-HEX кадры `~ … \r`, команды B0, 31E0 и 33E0.


[BmsTool V1.0.18.zip](./github/BmsTool%20V1.0.18.zip) - BmsTool


## 📚 Short BMS Protocol Documentation (Saihang)

## 1. General Information

| Parameter | Value |
| :--- | :--- |
| **Manufacturer** | Saihang Technology |
| **Interface** | RS232 |
| **Baud Rate** | 9600 |
| **Frame Start** | `~` (0x7E) |
| **Frame End** | `\r` (0x0D) |
| **Format** | ASCII-HEX |

---

## 2. Commands

| Command | Purpose | Example |
| :--- | :--- | :--- |
| **`11`** | Model | `~120146110000FDB0` |
| **`B0`** | Version | `~120146B00000FDA0` |
| **`B1`** | Serial Number | `~120146B10000FD9F` |
| **`31E0`** | Main Data (AnalogPack) | `~12014631E00201FD36` |
| **`33E0`** | Statuses (WarningPack) | `~12014633E00201FD34` |

---

## [Vuesp](https://github.com/bondrogeen/vuesp)

## Version History

### 7.0.1

- Переход на шаблон Vuesp 7.0.1 и `vuesp-components@7.0.3`: `ConfigFormat`, `servicePins`, UART-описание пинов, `protocol.modules.h`, `board-pins`, обновлённый ScriptRunner.
- BMS-драйвер сохранён в `src/bms`, `src/const/protocol.h` и `src/data/DataSchema.h`; поля `Device` и `$device.*` не изменились.
- GPIO5/6 закреплены за UART1 BMS как служебные пины (GPIO5 RX, GPIO6 TX); сборка очищена под ESP32-C3 (только `esp32-c3-devkitm-1`, без modbus/serial/i2c/usb/SD).
- CI и локальные проверки приведены к 7.0.1: config/board-pins/manifest/default-scripts/data-schema/protocol, typecheck, lint, bytecode, tests, build-web, `pio run` и `buildfs`.
- Главная страница BMS переведена на кастомный экран `BmsDashboard`: SOC-кольцо, напряжение/ток/мощность, ёмкость/полный заряд/циклы, 4 ячейки с разбросом и подсветкой min/max, 4 температуры, MOSFET, активные защиты и информация о BMS; экран только читает данные.

### 6.8.1

- Переход на шаблон Vuesp 6.8.x: `ConfigStore`, bytecode VM, AP+STA и `vuesp-components@6.5.0`.
- BMS-драйвер вынесен в `src/bms`, данные доступны через `$device.*`.
- CI собирает `esp32-c3-devkitm-1` firmware и LittleFS, запускает bytecode/TS-тесты.

## License

The MIT License (MIT)

Copyright (c) 2021-2025, bondrogeen

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
