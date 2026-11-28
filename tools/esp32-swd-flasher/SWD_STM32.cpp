#include "SWD_STM32.h"

#define SWD_DELAY_US() delayMicroseconds(1)

SWD_STM32::SWD_STM32(uint8_t pin_swdio, uint8_t pin_swclk, uint8_t pin_nrst)
    : _pin_swdio(pin_swdio), _pin_swclk(pin_swclk), _pin_nrst(pin_nrst) {
    memset(last_error, 0, sizeof(last_error));
}

void SWD_STM32::clockCycle() {
    digitalWrite(_pin_swclk, LOW);
    SWD_DELAY_US();
    digitalWrite(_pin_swclk, HIGH);
    SWD_DELAY_US();
}

void SWD_STM32::writeBit(bool bit) {
    digitalWrite(_pin_swdio, bit ? HIGH : LOW);
    digitalWrite(_pin_swclk, LOW);
    SWD_DELAY_US();
    digitalWrite(_pin_swclk, HIGH);
    SWD_DELAY_US();
}

bool SWD_STM32::readBit() {
    digitalWrite(_pin_swclk, LOW);
    SWD_DELAY_US();
    bool bit = (digitalRead(_pin_swdio) == HIGH);
    digitalWrite(_pin_swclk, HIGH);
    SWD_DELAY_US();
    return bit;
}

void SWD_STM32::turnAround(bool to_read) {
    if (to_read) {
        pinMode(_pin_swdio, INPUT_PULLUP);
    }
    clockCycle();
    if (!to_read) {
        pinMode(_pin_swdio, OUTPUT);
    }
}

void SWD_STM32::lineReset() {
    pinMode(_pin_swdio, OUTPUT);
    digitalWrite(_pin_swdio, HIGH);
    for (int i = 0; i < 56; i++) {
        clockCycle();
    }
    // Switch from JTAG to SWD: 0xE79E (LSB first)
    uint16_t switch_cmd = 0xE79E;
    for (int i = 0; i < 16; i++) {
        writeBit(switch_cmd & (1 << i));
    }
    digitalWrite(_pin_swdio, HIGH);
    for (int i = 0; i < 56; i++) {
        clockCycle();
    }
    digitalWrite(_pin_swdio, LOW);
    for (int i = 0; i < 8; i++) {
        clockCycle();
    }
}

uint8_t SWD_STM32::sendPacket(uint8_t request, uint32_t* data, bool is_write) {
    pinMode(_pin_swdio, OUTPUT);
    for (int i = 0; i < 8; i++) {
        writeBit((request >> i) & 1);
    }

    turnAround(true);

    uint8_t ack = 0;
    for (int i = 0; i < 3; i++) {
        if (readBit()) ack |= (1 << i);
    }

    if (ack != 1) {
        turnAround(false);
        return ack;
    }

    if (is_write) {
        turnAround(false);
        uint8_t parity = 0;
        uint32_t val = *data;
        for (int i = 0; i < 32; i++) {
            bool b = (val >> i) & 1;
            writeBit(b);
            parity ^= b;
        }
        writeBit(parity);
        digitalWrite(_pin_swdio, LOW);
        clockCycle();
    } else {
        uint32_t val = 0;
        uint8_t parity = 0;
        for (int i = 0; i < 32; i++) {
            bool b = readBit();
            if (b) val |= (1UL << i);
            parity ^= b;
        }
        (void)readBit(); // parity bit
        turnAround(false);
        digitalWrite(_pin_swdio, LOW);
        clockCycle();
        *data = val;
    }
    return 1;
}

static uint8_t makeRequest(bool ap, bool read, uint8_t addr) {
    uint8_t a2 = (addr >> 2) & 1;
    uint8_t a3 = (addr >> 3) & 1;
    uint8_t parity = ap ^ read ^ a2 ^ a3;
    return (1 << 0) | (ap << 1) | (read << 2) | (a2 << 3) | (a3 << 4) | (parity << 5) | (0 << 6) | (1 << 7);
}

bool SWD_STM32::writeDP(uint8_t addr, uint32_t val) {
    uint8_t req = makeRequest(false, false, addr);
    for (int retry = 0; retry < 5; retry++) {
        uint8_t ack = sendPacket(req, &val, true);
        if (ack == 1) return true;
        if (ack != 2) break;
        delayMicroseconds(50);
    }
    return false;
}

bool SWD_STM32::readDP(uint8_t addr, uint32_t* val) {
    uint8_t req = makeRequest(false, true, addr);
    for (int retry = 0; retry < 5; retry++) {
        uint8_t ack = sendPacket(req, val, false);
        if (ack == 1) return true;
        if (ack != 2) break;
        delayMicroseconds(50);
    }
    return false;
}

bool SWD_STM32::writeAP(uint8_t addr, uint32_t val) {
    writeDP(0x08, addr & 0xF0);
    uint8_t req = makeRequest(true, false, addr & 0x0C);
    for (int retry = 0; retry < 5; retry++) {
        uint8_t ack = sendPacket(req, &val, true);
        if (ack == 1) return true;
        if (ack != 2) break;
        delayMicroseconds(50);
    }
    return false;
}

bool SWD_STM32::readAP(uint8_t addr, uint32_t* val) {
    writeDP(0x08, addr & 0xF0);
    uint8_t req = makeRequest(true, true, addr & 0x0C);
    for (int retry = 0; retry < 5; retry++) {
        uint8_t ack = sendPacket(req, val, false);
        if (ack == 1) {
            return readDP(0x0C, val);
        }
        if (ack != 2) break;
        delayMicroseconds(50);
    }
    return false;
}

bool SWD_STM32::writeMem(uint32_t addr, uint32_t val) {
    if (!writeAP(0x00, 0x23000002)) return false;
    if (!writeAP(0x04, addr)) return false;
    return writeAP(0x0C, val);
}

bool SWD_STM32::readMem(uint32_t addr, uint32_t* val) {
    if (!writeAP(0x00, 0x23000002)) return false;
    if (!writeAP(0x04, addr)) return false;
    return readAP(0x0C, val);
}

uint32_t SWD_STM32::readMem32(uint32_t address) {
    uint32_t val = 0;
    readMem(address, &val);
    return val;
}

void SWD_STM32::resetTarget() {
    pinMode(_pin_nrst, OUTPUT);
    digitalWrite(_pin_nrst, LOW);
    delay(50);
    pinMode(_pin_nrst, INPUT_PULLUP);
    delay(100);
}

void SWD_STM32::haltTarget() {
    writeMem(DHCSR_ADDR, 0xA05F0003);
}

void SWD_STM32::resumeTarget() {
    writeMem(DHCSR_ADDR, 0xA05F0000);
    writeMem(AIRCR_ADDR, 0x05FA0004);
    delay(20);
    pinMode(_pin_nrst, INPUT_PULLUP);
    pinMode(_pin_swdio, INPUT_PULLUP);
    pinMode(_pin_swclk, INPUT_PULLUP);
}

bool SWD_STM32::begin() {
    pinMode(_pin_swdio, OUTPUT);
    pinMode(_pin_swclk, OUTPUT);
    pinMode(_pin_nrst, OUTPUT);
    digitalWrite(_pin_nrst, HIGH);
    digitalWrite(_pin_swclk, HIGH);
    digitalWrite(_pin_swdio, HIGH);
    delay(10);

    lineReset();

    uint32_t idcode = readIDCODE();
    if (idcode == 0 || idcode == 0xFFFFFFFF) {
        snprintf(last_error, sizeof(last_error), "IDCODE read failed (0x%08X)", idcode);
        return false;
    }

    writeDP(0x04, 0x50000000);
    uint32_t ctrl_stat = 0;
    for (int i = 0; i < 20; i++) {
        readDP(0x04, &ctrl_stat);
        if ((ctrl_stat & 0xA0000000) == 0xA0000000) {
            break;
        }
        delay(10);
    }

    haltTarget();
    return true;
}

uint32_t SWD_STM32::readIDCODE() {
    uint32_t id = 0;
    readDP(0x00, &id);
    return id;
}

bool SWD_STM32::waitFlashReady(uint32_t timeout_ms) {
    uint32_t start = millis();
    while (millis() - start < timeout_ms) {
        uint32_t sr = 0;
        if (readMem(FLASH_SR, &sr)) {
            if (!(sr & FLASH_SR_BSY)) {
                return true;
            }
        }
        delayMicroseconds(50);
    }
    snprintf(last_error, sizeof(last_error), "Flash BSY timeout");
    return false;
}

bool SWD_STM32::unlockFlash() {
    uint32_t cr = 0;
    readMem(FLASH_CR, &cr);
    if (!(cr & FLASH_CR_LOCK)) {
        return true;
    }
    writeMem(FLASH_KEYR, FLASH_KEY1);
    writeMem(FLASH_KEYR, FLASH_KEY2);
    readMem(FLASH_CR, &cr);
    if (cr & FLASH_CR_LOCK) {
        snprintf(last_error, sizeof(last_error), "Flash unlock failed (LOCK active)");
        return false;
    }
    return true;
}

bool SWD_STM32::lockFlash() {
    return writeMem(FLASH_CR, FLASH_CR_LOCK);
}

bool SWD_STM32::erasePage(uint32_t page_address) {
    if (!waitFlashReady()) return false;
    writeMem(FLASH_CR, FLASH_CR_PER);
    writeMem(FLASH_AR, page_address);
    writeMem(FLASH_CR, FLASH_CR_PER | FLASH_CR_STRT);
    bool ok = waitFlashReady(1000);
    writeMem(FLASH_CR, 0);
    return ok;
}

bool SWD_STM32::eraseSectorOrRange(uint32_t start_address, uint32_t length) {
    const uint32_t page_size = 2048;
    uint32_t current = start_address & ~(page_size - 1);
    uint32_t end = start_address + length;

    while (current < end) {
        if (!erasePage(current)) {
            snprintf(last_error, sizeof(last_error), "Page erase failed: 0x%08X", current);
            return false;
        }
        current += page_size;
    }
    return true;
}

bool SWD_STM32::writeWord(uint32_t address, uint32_t data) {
    uint16_t low_hw  = data & 0xFFFF;
    uint16_t high_hw = (data >> 16) & 0xFFFF;

    if (!waitFlashReady()) return false;
    writeMem(FLASH_CR, FLASH_CR_PG);

    writeAP(0x00, 0x23000001);
    writeAP(0x04, address);
    writeAP(0x0C, (uint32_t)low_hw);
    if (!waitFlashReady()) return false;

    writeAP(0x00, 0x23000001);
    writeAP(0x04, address + 2);
    writeAP(0x0C, ((uint32_t)high_hw) << 16);
    if (!waitFlashReady()) return false;

    writeMem(FLASH_CR, 0);
    return true;
}

bool SWD_STM32::writeBuffer(uint32_t address, const uint8_t* buffer, size_t length) {
    for (size_t i = 0; i < length; i += 4) {
        uint32_t word = 0xFFFFFFFF;
        size_t rem = length - i;
        if (rem >= 4) {
            memcpy(&word, buffer + i, 4);
        } else {
            memcpy(&word, buffer + i, rem);
        }
        if (!writeWord(address + i, word)) {
            snprintf(last_error, sizeof(last_error), "Write failed: 0x%08X", (uint32_t)(address + i));
            return false;
        }
    }
    return true;
}
