#pragma once
#include <Arduino.h>

/**
 * @file SWD_STM32.h
 * @brief ESP32 Bit-Bang ARM Cortex-M SWD & STM32F3 Flash Driver
 * @author Kadir Mercan
 */

class SWD_STM32 {
public:
    SWD_STM32(uint8_t pin_swdio, uint8_t pin_swclk, uint8_t pin_nrst);

    bool begin();
    void resetTarget();
    void haltTarget();
    void resumeTarget();
    uint32_t readIDCODE();

    // STM32F3 Flash Operations
    bool unlockFlash();
    bool lockFlash();
    bool erasePage(uint32_t page_address);
    bool eraseSectorOrRange(uint32_t start_address, uint32_t length);
    bool writeWord(uint32_t address, uint32_t data);
    bool writeBuffer(uint32_t address, const uint8_t* buffer, size_t length);
    uint32_t readMem32(uint32_t address);

    const char* getLastError() const { return last_error; }

private:
    uint8_t _pin_swdio;
    uint8_t _pin_swclk;
    uint8_t _pin_nrst;
    char last_error[64];

    // Core SWD Signaling & Packet Functions
    void clockCycle();
    void writeBit(bool bit);
    bool readBit();
    void lineReset();
    void turnAround(bool to_read);
    uint8_t sendPacket(uint8_t request, uint32_t* data, bool is_write);

    // DP & AP Register Operations
    bool writeDP(uint8_t addr, uint32_t val);
    bool readDP(uint8_t addr, uint32_t* val);
    bool writeAP(uint8_t addr, uint32_t val);
    bool readAP(uint8_t addr, uint32_t* val);
    bool writeMem(uint32_t addr, uint32_t val);
    bool readMem(uint32_t addr, uint32_t* val);
    bool waitFlashReady(uint32_t timeout_ms = 500);

    // Cortex-M Debug & STM32F3 Flash Registers
    static constexpr uint32_t DHCSR_ADDR = 0xE000EDF0;
    static constexpr uint32_t DEMCR_ADDR = 0xE000EDFC;
    static constexpr uint32_t AIRCR_ADDR = 0xE000ED0C;

    static constexpr uint32_t FLASH_R_BASE = 0x40022000;
    static constexpr uint32_t FLASH_ACR    = FLASH_R_BASE + 0x00;
    static constexpr uint32_t FLASH_KEYR   = FLASH_R_BASE + 0x04;
    static constexpr uint32_t FLASH_SR     = FLASH_R_BASE + 0x0C;
    static constexpr uint32_t FLASH_CR     = FLASH_R_BASE + 0x10;
    static constexpr uint32_t FLASH_AR     = FLASH_R_BASE + 0x14;

    static constexpr uint32_t FLASH_KEY1   = 0x45670123;
    static constexpr uint32_t FLASH_KEY2   = 0xCDEF89AB;

    static constexpr uint32_t FLASH_CR_PG   = (1 << 0);
    static constexpr uint32_t FLASH_CR_PER  = (1 << 1);
    static constexpr uint32_t FLASH_CR_MER  = (1 << 2);
    static constexpr uint32_t FLASH_CR_STRT = (1 << 6);
    static constexpr uint32_t FLASH_CR_LOCK = (1 << 7);
    static constexpr uint32_t FLASH_SR_BSY  = (1 << 0);
    static constexpr uint32_t FLASH_SR_EOP  = (1 << 5);
};
