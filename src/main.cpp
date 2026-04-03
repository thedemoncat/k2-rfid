/**
 *   ESP32 SvelteKit
 *
 *   A simple, secure and extensible framework for IoT projects for ESP32 platforms
 *   with responsive Sveltekit front-end built with TailwindCSS and DaisyUI.
 *   https://github.com/theelims/ESP32-sveltekit
 *
 *   Copyright (C) 2018 - 2023 rjwats
 *   Copyright (C) 2023 - 2025 theelims
 *
 *   All Rights Reserved. This software may be modified and distributed under
 *   the terms of the LGPL v3 license. See the LICENSE file for details.
 **/

#include <ESP32SvelteKit.h>
#include <ESPAsyncWebServer.h>

#include <SpoolRfidService.h>

#define SERIAL_BAUD_RATE 115200

AsyncWebServer server(80);

ESP32SvelteKit esp32sveltekit(&server);

SpoolRfidService spoolService(&server, &esp32sveltekit);

void setup()
{
    // start serial and filesystem
    Serial.begin(SERIAL_BAUD_RATE);

    // start ESP32-SvelteKit
    esp32sveltekit.begin();

    spoolService.begin();
}

void loop()
{
    // Keep this task alive: vTaskDelete(NULL) breaks TWDT on some ESP32-S3 / Arduino 3.x builds.
    // Networking and Spool RFID run in their own FreeRTOS tasks.
    vTaskDelay(portMAX_DELAY);
}

