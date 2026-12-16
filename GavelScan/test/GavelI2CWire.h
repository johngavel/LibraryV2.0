#ifndef __GAVEL_SCAN_TEST_GAVELI2CWIRE_H
#define __GAVEL_SCAN_TEST_GAVELI2CWIRE_H

#include "Arduino.h"
#include "GavelInterfaces.h"

struct MockTwoWire {
  byte currentAddr = 0;
  byte statusMap[128];

  MockTwoWire() {
    for (int i = 0; i < 128; ++i) statusMap[i] = 2; // NACK by default
  }
  void beginTransmission(byte addr) { currentAddr = addr; }
  byte endTransmission() { return (currentAddr < 128) ? statusMap[currentAddr] : 2; }
};

class MockI2CWire {
public:
  MockTwoWire wire;
  int takeCount = 0;
  int giveCount = 0;
  bool pinsReserved = false;

  void wireTake() { takeCount++; }
  void wireGive() { giveCount++; }
  MockTwoWire* getWire() { return &wire; }
  void reservePins(BackendPinSetup* ps) {
    if (ps) {
      pinsReserved = true;
      ps->addReservePin(0, 4, "I2C SDA");
      ps->addReservePin(0, 5, "I2C SCL");
    }
  }
};

inline MockI2CWire i2cWire;

#endif // __GAVEL_SCAN_TEST_GAVELI2CWIRE_H
