#pragma once

#include <sdkconfig.h>
#include <SPI.h>

// On ESP32-S3 the default Arduino SPI object uses HSPI (SPI3). Bit-banged CS + SPI3 on arbitrary
// GPIOs can fault (TG1WDT / double exception). MFRC522 uses FSPI (SPI2) instead.
#if CONFIG_IDF_TARGET_ESP32S3
extern SPIClass SPI_RFID;
#define MFRC522_SPI SPI_RFID
#else
#define MFRC522_SPI SPI
#endif
