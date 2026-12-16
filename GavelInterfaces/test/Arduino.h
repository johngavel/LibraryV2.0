#ifndef __GAVEL_INTERFACES_TEST_ARDUINO_H
#define __GAVEL_INTERFACES_TEST_ARDUINO_H

#include "../../GavelUtil/test/Arduino.h"

using byte = uint8_t;

struct IPAddress {
  uint8_t octets[4] = {0, 0, 0, 0};
  IPAddress() = default;
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) : octets{a, b, c, d} {}
};

#endif // __GAVEL_INTERFACES_TEST_ARDUINO_H
