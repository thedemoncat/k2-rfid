#include "SpoolRfidService.h"

#include <AsyncJson.h>
#include <ESP32SvelteKit.h>
#include <SPI.h>
#include <sdkconfig.h>
#include <cstring>

#include <ArduinoJson.h>

#include "spool/DB/matdb.h"
#include "spool/SpoolMfrc522Spi.h"

extern "C" {
#include "mbedtls/aes.h"
}

#if CONFIG_ESP_TASK_WDT_EN
#include <esp_task_wdt.h>
#endif

#if CONFIG_IDF_TARGET_ESP32S3
SPIClass SPI_RFID(FSPI);
#endif

namespace
{

static const char *TAG = "spool";

bool mfrc522VersionLooksValid(byte v)
{
    return v == 0x88 || v == 0x90 || v == 0x91 || v == 0x92;
}

} // namespace

SpoolRfidService::SpoolRfidService(AsyncWebServer *server, ESP32SvelteKit *sveltekit)
    : _server(server), _sveltekit(sveltekit), _mfrc522(SPOOL_RC522_SS_PIN, SPOOL_RC522_RST_PIN)
{
}

void SpoolRfidService::begin()
{
    _fs = _sveltekit->getFS();
    _security = _sveltekit->getSecurityManager();
    _dataMutex = xSemaphoreCreateMutex();
    if (!_dataMutex)
    {
        ESP_LOGE(TAG, "mutex alloc failed");
        return;
    }

    _spoolHex = "AB1240276A210100100000FF016500000100000000000000";

    loadSpoolHexFromFs();

    registerRoutes();

#if SPOOL_RFID_DEFER_MS > 0
    delay(SPOOL_RFID_DEFER_MS);
#endif
    initRfidHardware();
}

void SpoolRfidService::initRfidHardware()
{
    ESP_LOGI(TAG, "RFID HW start (defer was %d ms)", SPOOL_RFID_DEFER_MS);

#if SPOOL_RFID_SKIP_SPI
    ESP_LOGW(TAG, "SPOOL_RFID_SKIP_SPI: skipping SPI/MFRC522 (REST only)");
    return;
#endif

#if CONFIG_IDF_TARGET_ESP32S3
    ESP_LOGI(TAG, "SPI2(FSPI) pins SCK=%d MISO=%d MOSI=%d", SPOOL_SPI_SCLK, SPOOL_SPI_MISO, SPOOL_SPI_MOSI);
    SPI_RFID.begin(SPOOL_SPI_SCLK, SPOOL_SPI_MISO, SPOOL_SPI_MOSI, -1);
    ESP_LOGI(TAG, "SPI.begin OK");
#else
    SPI.begin(SPOOL_SPI_SCLK, SPOOL_SPI_MISO, SPOOL_SPI_MOSI, -1);
    ESP_LOGI(TAG, "SPI.begin OK");
#endif
    ESP_LOGI(TAG, "MFRC522 PCD_Init...");
    _mfrc522.PCD_Init();
    ESP_LOGI(TAG, "MFRC522 PCD_Init OK");

    // No module / floating MISO: version reads unstable or invalid; do not start PICC poll (avoids TG1WDT).
    delay(2);
    const byte ver1 = _mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
    delay(2);
    const byte ver2 = _mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
    if (ver1 != ver2 || !mfrc522VersionLooksValid(ver1))
    {
        ESP_LOGW(TAG,
                 "MFRC522 not detected (VersionReg 0x%02X / 0x%02X). Is the module wired? SPI bus released; RFID poll disabled.",
                 ver1, ver2);
#if CONFIG_IDF_TARGET_ESP32S3
        SPI_RFID.end();
#else
        SPI.end();
#endif
        return;
    }
    ESP_LOGI(TAG, "MFRC522 present, version 0x%02X", ver1);

    for (byte i = 0; i < 6; i++)
    {
        _key.keyByte[i] = 0xFF;
    }

    BaseType_t ok = xTaskCreatePinnedToCore(rfidTaskThunk, "spool_rfid", 8192, this, 1, nullptr, 1);
    if (ok != pdPASS)
    {
        ESP_LOGE(TAG, "RFID task create failed");
    }
    else
    {
        ESP_LOGI(TAG, "spool_rfid task created");
    }
}

void SpoolRfidService::loadSpoolHexFromFs()
{
    if (_fs->exists("/spool.ini"))
    {
        File file = _fs->open("/spool.ini", "r");
        if (file)
        {
            _spoolHex = file.readString();
            _spoolHex.trim();
            file.close();
        }
    }
    else
    {
        File wf = _fs->open("/spool.ini", "w");
        if (wf)
        {
            wf.print(_spoolHex);
            wf.close();
        }
    }
}

void SpoolRfidService::saveSpoolIniUnlocked()
{
    File file = _fs->open("/spool.ini", "w");
    if (file)
    {
        file.print(_spoolHex);
        file.close();
    }
}

String SpoolRfidService::materialLengthCode(const String &weightLabel) const
{
    if (weightLabel == "1 KG")
    {
        return "0330";
    }
    if (weightLabel == "750 G")
    {
        return "0247";
    }
    if (weightLabel == "600 G")
    {
        return "0198";
    }
    if (weightLabel == "500 G")
    {
        return "0165";
    }
    if (weightLabel == "250 G")
    {
        return "0082";
    }
    return "0330";
}

bool SpoolRfidService::buildSpoolPayload(const String &materialTypeId,
                                          const String &materialColorHex,
                                          const String &materialWeightLabel,
                                          String &outHex) const
{
    String color = materialColorHex;
    color.replace("#", "");
    if (color.length() == 6)
    {
        color = "0" + color;
    }
    String filamentId = "1" + materialTypeId;
    const String vendorId = "0276";
    String filamentLen = materialLengthCode(materialWeightLabel);
    long serialNum = random(100000, 999999);
    String serialStr = String(serialNum);
    while (serialStr.length() < 6)
    {
        serialStr = "0" + serialStr;
    }
    const String reserve = "000000";
    outHex = "AB124" + vendorId + "A2" + filamentId + color + filamentLen + serialStr + reserve + "00000000";
    return outHex.length() == 48;
}

void SpoolRfidService::registerRoutes()
{
    auto sendMaterialDb = [this](AsyncWebServerRequest *request)
    {
        if (_fs->exists("/matdb.gz"))
        {
            request->send(*_fs, "/matdb.gz", "application/json", false);
            return;
        }
        AsyncWebServerResponse *response =
            request->beginResponse(200, "application/json", (const uint8_t *)material_database, sizeof(material_database));
        response->addHeader("Content-Encoding", "gzip");
        request->send(response);
    };

    _server->on("/rest/spool/materialDatabase", HTTP_GET,
                _security->wrapRequest(sendMaterialDb, AuthenticationPredicates::NONE_REQUIRED));
    _server->on("/material_database.json", HTTP_GET,
                _security->wrapRequest(sendMaterialDb, AuthenticationPredicates::NONE_REQUIRED));

    auto postSpool = [this](AsyncWebServerRequest *request, JsonVariant &json)
    {
        if (!json.is<JsonObject>())
        {
            request->send(400);
            return;
        }
        JsonObject o = json.as<JsonObject>();
        if (o["materialType"].isNull() || o["materialColor"].isNull() || o["materialWeight"].isNull())
        {
            request->send(400);
            return;
        }
        String built;
        if (!buildSpoolPayload(o["materialType"].as<String>(), o["materialColor"].as<String>(), o["materialWeight"].as<String>(), built))
        {
            request->send(400);
            return;
        }
        xSemaphoreTake(_dataMutex, portMAX_DELAY);
        _spoolHex = built;
        _armedWrite = true;
        saveSpoolIniUnlocked();
        xSemaphoreGive(_dataMutex);
        request->send(200, "application/json", "{\"ok\":true}");
    };
    {
        AsyncCallbackJsonWebHandler *h =
            new AsyncCallbackJsonWebHandler("/rest/spool/data", _security->wrapCallback(postSpool, AuthenticationPredicates::NONE_REQUIRED));
        h->setMethod(HTTP_POST);
        _server->addHandler(h);
    }

    auto getStatus = [this](AsyncWebServerRequest *request)
    {
        xSemaphoreTake(_dataMutex, portMAX_DELAY);
        AsyncJsonResponse *response = new AsyncJsonResponse();
        JsonObject root = response->getRoot();
        root["spool_hex"] = _spoolHex;
        root["tag_uid"] = _lastUidHex;
        root["tag_read_ok"] = _lastReadOk;
        root["tag_read_error"] = _lastReadError;
        root["tag_plain_hex"] = _lastPlainHex;
        root["tag_material_type"] = _tagMaterialType;
        root["tag_color"] = _tagColorHex;
        root["tag_weight"] = _tagWeightLabel;
        root["tag_read_ms"] = _lastReadMillis;
        root["armed_write"] = _armedWrite;
        xSemaphoreGive(_dataMutex);
        response->setLength();
        request->send(response);
    };
    _server->on("/rest/spool/status", HTTP_GET,
                _security->wrapRequest(getStatus, AuthenticationPredicates::NONE_REQUIRED));

    auto disarm = [this](AsyncWebServerRequest *request)
    {
        xSemaphoreTake(_dataMutex, portMAX_DELAY);
        _armedWrite = false;
        xSemaphoreGive(_dataMutex);
        request->send(200, "application/json", "{\"ok\":true}");
    };
    _server->on("/rest/spool/disarm", HTTP_POST, _security->wrapRequest(disarm, AuthenticationPredicates::NONE_REQUIRED));

    auto getPresets = [this](AsyncWebServerRequest *request)
    {
        if (_fs->exists("/spool_presets.json"))
        {
            request->send(*_fs, "/spool_presets.json", "application/json", false);
            return;
        }
        request->send(200, "application/json", "{\"presets\":[]}");
    };
    _server->on("/rest/spool/presets", HTTP_GET,
                _security->wrapRequest(getPresets, AuthenticationPredicates::NONE_REQUIRED));

    auto postPreset = [this](AsyncWebServerRequest *request, JsonVariant &json)
    {
        if (!json.is<JsonObject>())
        {
            request->send(400);
            return;
        }
        JsonObject o = json.as<JsonObject>();
        if (o["label"].isNull() || o["materialType"].isNull() || o["materialColor"].isNull() || o["materialWeight"].isNull())
        {
            request->send(400);
            return;
        }
        JsonDocument doc;
        if (_fs->exists("/spool_presets.json"))
        {
            File f = _fs->open("/spool_presets.json", "r");
            if (f)
            {
                deserializeJson(doc, f);
                f.close();
            }
        }
        if (!doc["presets"].is<JsonArray>())
        {
            doc["presets"].to<JsonArray>();
        }
        JsonArray arr = doc["presets"].as<JsonArray>();
        if (arr.size() >= 24)
        {
            request->send(400, "application/json", "{\"error\":\"max_presets\"}");
            return;
        }
        JsonObject p = arr.add<JsonObject>();
        p["id"] = String(millis()) + "_" + String(random(10000, 99999));
        p["label"] = o["label"].as<String>();
        p["brand"] = o["brand"].isNull() ? "" : o["brand"].as<String>();
        p["materialType"] = o["materialType"].as<String>();
        p["materialColor"] = o["materialColor"].as<String>();
        p["materialWeight"] = o["materialWeight"].as<String>();

        File wf = _fs->open("/spool_presets.json", "w");
        if (!wf)
        {
            request->send(500);
            return;
        }
        serializeJson(doc, wf);
        wf.close();
        request->send(200, "application/json", "{\"ok\":true}");
    };
    {
        AsyncCallbackJsonWebHandler *h =
            new AsyncCallbackJsonWebHandler("/rest/spool/presets", _security->wrapCallback(postPreset, AuthenticationPredicates::NONE_REQUIRED));
        h->setMethod(HTTP_POST);
        _server->addHandler(h);
    }

    auto deletePreset = [this](AsyncWebServerRequest *request)
    {
        if (!request->hasParam("id"))
        {
            request->send(400);
            return;
        }
        String id = request->getParam("id")->value();
        JsonDocument doc;
        if (_fs->exists("/spool_presets.json"))
        {
            File f = _fs->open("/spool_presets.json", "r");
            if (f)
            {
                deserializeJson(doc, f);
                f.close();
            }
        }
        JsonArray arr = doc["presets"].as<JsonArray>();
        if (arr.isNull())
        {
            request->send(404);
            return;
        }
        JsonDocument out;
        JsonArray dst = out["presets"].to<JsonArray>();
        bool found = false;
        for (JsonObject o : arr)
        {
            if (o["id"].as<String>() == id)
            {
                found = true;
                continue;
            }
            JsonObject n = dst.add<JsonObject>();
            n["id"] = o["id"];
            n["label"] = o["label"];
            n["brand"] = o["brand"];
            n["materialType"] = o["materialType"];
            n["materialColor"] = o["materialColor"];
            n["materialWeight"] = o["materialWeight"];
        }
        if (!found)
        {
            request->send(404);
            return;
        }
        File wf = _fs->open("/spool_presets.json", "w");
        if (!wf)
        {
            request->send(500);
            return;
        }
        serializeJson(out, wf);
        wf.close();
        request->send(200, "application/json", "{\"ok\":true}");
    };
    _server->on("/rest/spool/presets", HTTP_DELETE,
                _security->wrapRequest(deletePreset, AuthenticationPredicates::NONE_REQUIRED));

    ESP_LOGI(TAG, "Spool REST routes registered");
}

void SpoolRfidService::createEncryptionKey()
{
    int x = 0;
    byte uid[16];
    byte bufOut[16];
    for (int i = 0; i < 16; i++)
    {
        if (x >= 4)
        {
            x = 0;
        }
        uid[i] = _mfrc522.uid.uidByte[x];
        x++;
    }
    _aes.encrypt(0, uid, bufOut);
    for (int i = 0; i < 6; i++)
    {
        _ekey.keyByte[i] = bufOut[i];
    }
}

void SpoolRfidService::rfidTaskThunk(void *param)
{
#if CONFIG_ESP_TASK_WDT_EN
    esp_task_wdt_add(nullptr);
#endif
    static_cast<SpoolRfidService *>(param)->runRfidTaskLoop();
}

void SpoolRfidService::runRfidTaskLoop()
{
    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_LOGI(TAG, "spool_rfid: poll loop start");
    pinMode(SPOOL_BUZZER_PIN, OUTPUT);

    for (;;)
    {
#if CONFIG_ESP_TASK_WDT_EN
        esp_task_wdt_reset();
#endif
        if (!_mfrc522.PICC_IsNewCardPresent())
        {
            vTaskDelay(pdMS_TO_TICKS(40));
            continue;
        }
        if (!_mfrc522.PICC_ReadCardSerial())
        {
            vTaskDelay(pdMS_TO_TICKS(40));
            continue;
        }

        bool encrypted = false;

        MFRC522::PICC_Type piccType = _mfrc522.PICC_GetType(_mfrc522.uid.sak);
        if (piccType != MFRC522::PICC_TYPE_MIFARE_MINI && piccType != MFRC522::PICC_TYPE_MIFARE_1K &&
            piccType != MFRC522::PICC_TYPE_MIFARE_4K)
        {
            tone(SPOOL_BUZZER_PIN, 400, 400);
            vTaskDelay(pdMS_TO_TICKS(2000));
            _mfrc522.PICC_HaltA();
            _mfrc522.PCD_StopCrypto1();
            continue;
        }

        createEncryptionKey();

        MFRC522::StatusCode status =
            (MFRC522::StatusCode)_mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, 7, &_key, &(_mfrc522.uid));
        if (status != MFRC522::STATUS_OK)
        {
            if (!_mfrc522.PICC_IsNewCardPresent())
            {
                continue;
            }
            if (!_mfrc522.PICC_ReadCardSerial())
            {
                continue;
            }
            status = (MFRC522::StatusCode)_mfrc522.PCD_Authenticate(MFRC522::PICC_CMD_MF_AUTH_KEY_A, 7, &_ekey, &(_mfrc522.uid));
            if (status != MFRC522::STATUS_OK)
            {
                tone(SPOOL_BUZZER_PIN, 400, 150);
                vTaskDelay(pdMS_TO_TICKS(300));
                tone(SPOOL_BUZZER_PIN, 400, 150);
                vTaskDelay(pdMS_TO_TICKS(2000));
                _mfrc522.PICC_HaltA();
                _mfrc522.PCD_StopCrypto1();
                continue;
            }
            encrypted = true;
        }

        uint8_t cipher48[48];
        byte rbuf[18];
        byte rsize = sizeof(rbuf);
        bool readSnapOk = true;
        for (int bi = 0; bi < 3; bi++)
        {
            rsize = sizeof(rbuf);
            MFRC522::StatusCode rs =
                (MFRC522::StatusCode)_mfrc522.MIFARE_Read((byte)(4 + bi), rbuf, &rsize);
            if (rs != MFRC522::STATUS_OK)
            {
                readSnapOk = false;
                break;
            }
            memcpy(cipher48 + bi * 16, rbuf, 16);
        }
        if (readSnapOk)
        {
            captureTagReadSnapshot(_mfrc522.uid.uidByte, _mfrc522.uid.size, cipher48);
        }

        bool doWrite = false;
        String localHex;
        xSemaphoreTake(_dataMutex, portMAX_DELAY);
        doWrite = _armedWrite;
        localHex = _spoolHex;
        xSemaphoreGive(_dataMutex);

        if (doWrite)
        {
            byte blockData[17];
            byte encData[16];
            int blockID = 4;
            for (int i = 0; i < localHex.length(); i += 16)
            {
                localHex.substring(i, i + 16).getBytes(blockData, 17);
                if (blockID >= 4 && blockID < 7)
                {
                    _aes.encrypt(1, blockData, encData);
                    _mfrc522.MIFARE_Write(blockID, encData, 16);
                }
                blockID++;
            }

            if (!encrypted)
            {
                byte buffer[18];
                byte byteCount = sizeof(buffer);
                byte block = 7;
                status = _mfrc522.MIFARE_Read(block, buffer, &byteCount);
                (void)status;
                int y = 0;
                for (int i = 10; i < 16; i++)
                {
                    buffer[i] = _ekey.keyByte[y];
                    y++;
                }
                for (int i = 0; i < 6; i++)
                {
                    buffer[i] = _ekey.keyByte[i];
                }
                _mfrc522.MIFARE_Write(7, buffer, 16);
            }

            xSemaphoreTake(_dataMutex, portMAX_DELAY);
            _armedWrite = false;
            xSemaphoreGive(_dataMutex);
            tone(SPOOL_BUZZER_PIN, 1000, 200);
        }
        else
        {
            tone(SPOOL_BUZZER_PIN, 700, 100);
        }

        _mfrc522.PICC_HaltA();
        _mfrc522.PCD_StopCrypto1();
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void SpoolRfidService::captureTagReadSnapshot(const byte *uid, byte uidLen, const uint8_t *cipher48)
{
    uint8_t plain[48];
    if (!mbedtlsAes128EcbDecrypt3Blocks(cipher48, plain))
    {
        xSemaphoreTake(_dataMutex, portMAX_DELAY);
        _lastUidHex = "";
        for (byte i = 0; i < uidLen; i++)
        {
            char hx[4];
            snprintf(hx, sizeof(hx), "%02X", uid[i]);
            _lastUidHex += hx;
        }
        _lastReadOk = false;
        _lastReadError = "aes_decrypt";
        _lastPlainHex = "";
        _tagMaterialType = "";
        _tagColorHex = "";
        _tagWeightLabel = "";
        _lastReadMillis = millis();
        xSemaphoreGive(_dataMutex);
        return;
    }
    String plainStr;
    for (int i = 0; i < 48; i++)
    {
        if (plain[i] < 32 || plain[i] > 126)
        {
            xSemaphoreTake(_dataMutex, portMAX_DELAY);
            _lastUidHex = "";
            for (byte j = 0; j < uidLen; j++)
            {
                char hx[4];
                snprintf(hx, sizeof(hx), "%02X", uid[j]);
                _lastUidHex += hx;
            }
            _lastReadOk = false;
            _lastReadError = "non_ascii";
            _lastPlainHex = "";
            _tagMaterialType = "";
            _tagColorHex = "";
            _tagWeightLabel = "";
            _lastReadMillis = millis();
            xSemaphoreGive(_dataMutex);
            return;
        }
        plainStr += (char)plain[i];
    }
    String uidHex;
    for (byte i = 0; i < uidLen; i++)
    {
        char hx[4];
        snprintf(hx, sizeof(hx), "%02X", uid[i]);
        uidHex += hx;
    }
    if (plainStr.length() != 48 || !plainStr.startsWith("AB124"))
    {
        xSemaphoreTake(_dataMutex, portMAX_DELAY);
        _lastUidHex = uidHex;
        _lastReadOk = false;
        _lastReadError = "bad_prefix";
        _lastPlainHex = plainStr;
        _tagMaterialType = "";
        _tagColorHex = "";
        _tagWeightLabel = "";
        _lastReadMillis = millis();
        xSemaphoreGive(_dataMutex);
        return;
    }
    String matId, colorHex, weight;
    parsePlainPayload(plainStr, matId, colorHex, weight);
    xSemaphoreTake(_dataMutex, portMAX_DELAY);
    _lastUidHex = uidHex;
    _lastPlainHex = plainStr;
    _lastReadOk = true;
    _lastReadError = "";
    _tagMaterialType = matId;
    _tagColorHex = colorHex;
    _tagWeightLabel = weight;
    _lastReadMillis = millis();
    xSemaphoreGive(_dataMutex);
}

bool SpoolRfidService::mbedtlsAes128EcbDecrypt3Blocks(const uint8_t *cipher48, uint8_t *plain48)
{
    static const uint8_t kDataKey[16] = {
        72, 64, 67, 70, 107, 82, 110, 122, 64, 75, 65, 116, 66, 74, 112, 50};
    mbedtls_aes_context ctx;
    mbedtls_aes_init(&ctx);
    if (mbedtls_aes_setkey_dec(&ctx, kDataKey, 128) != 0)
    {
        mbedtls_aes_free(&ctx);
        return false;
    }
    for (int b = 0; b < 3; b++)
    {
        if (mbedtls_aes_crypt_ecb(&ctx, MBEDTLS_AES_DECRYPT, cipher48 + b * 16, plain48 + b * 16) != 0)
        {
            mbedtls_aes_free(&ctx);
            return false;
        }
    }
    mbedtls_aes_free(&ctx);
    return true;
}

bool SpoolRfidService::parsePlainPayload(const String &plain, String &matId, String &colorHex, String &weightLabel)
{
    if (plain.length() != 48 || !plain.startsWith("AB124"))
    {
        return false;
    }
    if (plain.length() < 28)
    {
        return false;
    }
    String filamentId = plain.substring(11, 17);
    if (filamentId.length() != 6 || filamentId.charAt(0) != '1')
    {
        return false;
    }
    matId = filamentId.substring(1);
    String color7 = plain.substring(17, 24);
    if (color7.length() == 7)
    {
        colorHex = "#" + color7.substring(1);
    }
    else
    {
        colorHex = "#000000";
    }
    String lenCode = plain.substring(24, 28);
    weightLabel = lengthCodeToWeightLabel(lenCode);
    return true;
}

String SpoolRfidService::lengthCodeToWeightLabel(const String &code)
{
    if (code == "0330")
    {
        return "1 KG";
    }
    if (code == "0247")
    {
        return "750 G";
    }
    if (code == "0198")
    {
        return "600 G";
    }
    if (code == "0165")
    {
        return "500 G";
    }
    if (code == "0082")
    {
        return "250 G";
    }
    return code;
}

