#include "Unit_4RELAY.h"

bool UNIT_4RELAY::begin(TwoWire *wire, uint8_t sda, uint8_t scl) {
    _wire = wire;
    _sda  = sda;
    _scl  = scl;
    if (!_wire->begin((int)_sda, (int)_scl, (uint32_t)0U))
        return false;
    _wire->beginTransmission(UNIT_4RELAY_ADDR);
    return _wire->endTransmission() == 0;
}

bool UNIT_4RELAY::write1Byte(uint8_t address, uint8_t register_address, uint8_t data) {
    _wire->beginTransmission(address);
    _wire->write(register_address);
    _wire->write(data);
    return _wire->endTransmission() == 0;
}

bool UNIT_4RELAY::Init(bool mode) {
    return write1Byte(UNIT_4RELAY_ADDR, UNIT_4RELAY_REG, mode) &&
           write1Byte(UNIT_4RELAY_ADDR, UNIT_4RELAY_RELAY_REG, 0);
}

bool UNIT_4RELAY::read1Byte(uint8_t address, uint8_t register_address, uint8_t &data) {
    _wire->beginTransmission(address);
    _wire->write(register_address);
    if (_wire->endTransmission() != 0 || _wire->requestFrom(address, uint8_t(1)) != 1)
        return false;
    data = _wire->read();
    return true;
}

bool UNIT_4RELAY::probe() {
    uint8_t stateFromDevice;
    return read1Byte(UNIT_4RELAY_ADDR, UNIT_4RELAY_RELAY_REG, stateFromDevice);
}

// The relay register: bits 0-3 the relays, bits 4-7 their LEDs
bool UNIT_4RELAY::readRelays(uint8_t &state) {
    return read1Byte(UNIT_4RELAY_ADDR, UNIT_4RELAY_RELAY_REG, state);
}

bool UNIT_4RELAY::writeRelays(uint8_t state) {
    return write1Byte(UNIT_4RELAY_ADDR, UNIT_4RELAY_RELAY_REG, state);
}

bool UNIT_4RELAY::relayWrite(uint8_t number, bool state) {
    if (number > 3)
        return false;
    uint8_t stateFromDevice;
    if (!read1Byte(UNIT_4RELAY_ADDR, UNIT_4RELAY_RELAY_REG, stateFromDevice))
        return false;
    if (state)
        stateFromDevice |= (0x01 << number);
    else
        stateFromDevice &= ~(0x01 << number);
    return write1Byte(UNIT_4RELAY_ADDR, UNIT_4RELAY_RELAY_REG, stateFromDevice);
}