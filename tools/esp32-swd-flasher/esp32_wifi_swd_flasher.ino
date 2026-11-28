/**
 * @file esp32_wifi_swd_flasher.ino
 * @brief ESP32 Hybrid (USB Serial + Wi-Fi) STM32 SWD Flasher
 * @author Kadir Mercan
 *
 * Hardware Connections:
 * - ESP32 GPIO 13 -> STM32 PA13 (Pin 46 / SWDIO)
 * - ESP32 GPIO 14 -> STM32 PA14 (Pin 49 / SWCLK)
 * - ESP32 GPIO 15 -> STM32 NRST (Pin 7  / RESET)
 * - Common GND    -> STM32 GND (VSS)
 * - 3.3V          -> STM32 VDD & VDDA
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include "SWD_STM32.h"

// --- Pin Definitions ---
static constexpr uint8_t PIN_SWDIO = 13;
static constexpr uint8_t PIN_SWCLK = 14;
static constexpr uint8_t PIN_NRST  = 15;

SWD_STM32 swd(PIN_SWDIO, PIN_SWCLK, PIN_NRST);
WebServer server(80);

static constexpr uint32_t FLASH_BASE = 0x08000000;

// --- USB Serial Programming Protocol ---
void processSerialCommands() {
    if (!Serial.available()) return;

    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    if (cmd == "PING") {
        Serial.println("PONG");
    }
    else if (cmd == "PROBE") {
        swd.resetTarget();
        if (swd.begin()) {
            uint32_t id = swd.readIDCODE();
            Serial.printf("OK IDCODE:0x%08X\n", id);
        } else {
            Serial.printf("ERR %s\n", swd.getLastError());
        }
    }
    else if (cmd == "RESET") {
        swd.resetTarget();
        swd.resumeTarget();
        Serial.println("OK RESET");
    }
    else if (cmd.startsWith("FLASH ")) {
        uint32_t total_size = cmd.substring(6).toInt();
        if (total_size == 0 || total_size > 256 * 1024) {
            Serial.println("ERR INVALID_SIZE");
            return;
        }

        swd.resetTarget();
        if (!swd.begin()) {
            Serial.printf("ERR SWD_FAIL: %s\n", swd.getLastError());
            return;
        }
        if (!swd.unlockFlash()) {
            Serial.printf("ERR UNLOCK_FAIL: %s\n", swd.getLastError());
            return;
        }

        // Erase required pages (STM32F3xx 2 KB page size)
        uint32_t erase_len = ((total_size + 2047) / 2048) * 2048;
        if (!swd.eraseSectorOrRange(FLASH_BASE, erase_len)) {
            Serial.printf("ERR ERASE_FAIL: %s\n", swd.getLastError());
            return;
        }

        Serial.println("READY");

        uint8_t buf[64];
        uint32_t written = 0;
        unsigned long last_rx = millis();

        while (written < total_size) {
            size_t to_read = min((size_t)sizeof(buf), (size_t)(total_size - written));
            size_t bytes_read = 0;

            while (bytes_read < to_read) {
                if (Serial.available()) {
                    buf[bytes_read++] = Serial.read();
                    last_rx = millis();
                } else if (millis() - last_rx > 4000) {
                    Serial.println("ERR TIMEOUT");
                    return;
                }
            }

            if (!swd.writeBuffer(FLASH_BASE + written, buf, to_read)) {
                Serial.printf("ERR WRITE_FAIL: %s\n", swd.getLastError());
                return;
            }

            written += to_read;
            Serial.write('#');
        }

        swd.lockFlash();
        uint32_t first_word = swd.readMem32(FLASH_BASE);
        uint32_t reset_vec  = swd.readMem32(FLASH_BASE + 4);
        swd.resumeTarget();
        Serial.printf("\nOK FLASHED %u BYTES | SP:0x%08X PC:0x%08X\n", written, first_word, reset_vec);
    }
    else if (cmd.startsWith("READ ")) {
        uint32_t addr = strtoul(cmd.substring(5).c_str(), NULL, 16);
        uint32_t val = swd.readMem32(addr);
        Serial.printf("VAL 0x%08X:0x%08X\n", addr, val);
    }
}

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <title>ESP32 STM32 SWD Flasher</title>
  <style>
    body { background: #0f141c; color: #e2e8f0; font-family: sans-serif; display: flex; justify-content: center; align-items: center; min-height: 100vh; margin: 0; }
    .card { background: #182232; border: 1px solid #263852; border-radius: 12px; padding: 28px; width: 480px; }
    h2 { color: #00e5ff; margin-bottom: 16px; font-size: 1.2rem; }
    .btn { background: #00e5ff; color: #000; border: none; padding: 10px 16px; border-radius: 6px; font-weight: bold; cursor: pointer; width: 100%; margin-top: 12px; }
  </style>
</head>
<body>
  <div class="card">
    <h2>ESP32 STM32 SWD FLASHER</h2>
    <p>ESP32 SWD bridge is ready for STM32F373 programming and target reset.</p>
    <button class="btn" onclick="fetch('/reset',{method:'POST'}).then(r=>alert('Target Reset'))">Reset STM32 Target</button>
  </div>
</body>
</html>
)rawliteral";

void handleRoot() { server.send(200, "text/html", INDEX_HTML); }
void handleReset() {
    swd.resetTarget();
    swd.resumeTarget();
    server.send(200, "text/plain", "STM32 Target Reset.");
}

void setup() {
    Serial.begin(115200);
    delay(200);

    WiFi.mode(WIFI_AP);
    WiFi.softAP("STM32-SWD-Flasher", "12345678");

    server.on("/", HTTP_GET, handleRoot);
    server.on("/reset", HTTP_POST, handleReset);
    server.begin();

    swd.begin();
    Serial.println("\n[ESP32_SWD_FLASHER_READY]");
}

void loop() {
    server.handleClient();
    processSerialCommands();
}
