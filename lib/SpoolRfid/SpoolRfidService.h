#ifndef SpoolRfidService_h
#define SpoolRfidService_h

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <FS.h>
#include <SecurityManager.h>

#include "SpoolPins.h"
#include "spool/AES/AES.h"
#include "spool/MFRC522/MFRC522.h"

class ESP32SvelteKit;

/**
 * MFRC522 + AES, gzip material DB over REST, spool hex payload for tag programming.
 * Wi‑Fi/AP is handled by ESP32-SvelteKit — not duplicated here.
 */
class SpoolRfidService
{
public:
    SpoolRfidService(AsyncWebServer *server, ESP32SvelteKit *sveltekit);

    void begin();

private:
    AsyncWebServer *_server;
    ESP32SvelteKit *_sveltekit;
    FS *_fs;
    SecurityManager *_security;

    MFRC522 _mfrc522;
    AES _aes;
    MFRC522::MIFARE_Key _key{};
    MFRC522::MIFARE_Key _ekey{};

    SemaphoreHandle_t _dataMutex{nullptr};

    String _spoolHex;

    /// Last successful read from tag (blocks 4-6, AES), before optional write
    String _lastUidHex;
    String _lastPlainHex;
    bool _lastReadOk{false};
    String _lastReadError;
    String _tagMaterialType;
    String _tagColorHex;
    String _tagWeightLabel;
    uint32_t _lastReadMillis{0};

    /// After POST /rest/spool/data — next tag tap will program; otherwise only read
    bool _armedWrite{false};

    void registerRoutes();
    void loadSpoolHexFromFs();
    void saveSpoolIniUnlocked();
    String materialLengthCode(const String &weightLabel) const;
    bool buildSpoolPayload(const String &materialTypeId,
                           const String &materialColorHex,
                           const String &materialWeightLabel,
                           String &outHex) const;

    void initRfidHardware();

    static void rfidTaskThunk(void *param);
    void runRfidTaskLoop();
    void createEncryptionKey();

    void captureTagReadSnapshot(const byte *uid, byte uidLen, const uint8_t *cipher48);
    static bool mbedtlsAes128EcbDecrypt3Blocks(const uint8_t *cipher48, uint8_t *plain48);
    static bool parsePlainPayload(const String &plain, String &matId, String &colorHex, String &weightLabel);
    static String lengthCodeToWeightLabel(const String &code);
};

#endif
