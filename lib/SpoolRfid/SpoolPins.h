#ifndef SPOOL_PINS_H
#define SPOOL_PINS_H

// MFRC522 SPI. ESP32-S3: SPI2 (FSPI) IO_MUX defaults — SCLK=12, MOSI=11, MISO=13 (ESP-IDF).
// SPOOL_RC522_SS_PIN = NSS (chip select). На платах MFRC522 этот вывод часто подписан «SDA» — в SPI это всё равно NSS, не I2C.
// RST = NRSTPD на модуле (часто «RST»). Override via build_flags.

#ifndef SPOOL_SPI_SCLK
#define SPOOL_SPI_SCLK 12
#endif
#ifndef SPOOL_SPI_MISO
#define SPOOL_SPI_MISO 13
#endif
#ifndef SPOOL_SPI_MOSI
#define SPOOL_SPI_MOSI 11
#endif

#ifndef SPOOL_RC522_SS_PIN
#define SPOOL_RC522_SS_PIN 10 // → «SDA» на модуле RC522 (NSS)
#endif
#ifndef SPOOL_RC522_RST_PIN
#define SPOOL_RC522_RST_PIN 5
#endif

// Do NOT use GPIO 26–32 (flash/PSRAM SPI on ESP32-S3-WROOM) or 33–37 (octal PSRAM).
// GPIO 27 was a bad default: configuring it as OUTPUT breaks in-package flash → TG1WDT / panic.
#ifndef SPOOL_BUZZER_PIN
#define SPOOL_BUZZER_PIN 15
#endif

// Delay before SPI + MFRC522 init (ms). Early init can trigger TG1WDT with WiFi/SPI contention on ESP32-S3.
#ifndef SPOOL_RFID_DEFER_MS
#define SPOOL_RFID_DEFER_MS 400
#endif

// Set to 1 (build_flags) to never touch SPI/MFRC522 (REST only).
#ifndef SPOOL_RFID_SKIP_SPI
#define SPOOL_RFID_SKIP_SPI 0
#endif
// If RC522 is not wired, VersionReg check fails and the RFID poll task is not started (no idle SPI spam).

#endif
