#ifndef __GAVEL_SERIALPORT_TEST_ARDUINO_H
#define __GAVEL_SERIALPORT_TEST_ARDUINO_H

#include "../../GavelUtil/test/Arduino.h"

struct MockSerial {
  int rxPin = -1;
  int txPin = -1;
  unsigned long baud = 0;
  bool begun = false;
  void setRX(int p) { rxPin = p; }
  void setTX(int p) { txPin = p; }
  void begin(unsigned long b = 0) {
    baud = b;
    begun = true;
  }
};

inline MockSerial Serial;
inline MockSerial Serial1;

#endif // __GAVEL_SERIALPORT_TEST_ARDUINO_H
