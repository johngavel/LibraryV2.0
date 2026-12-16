#ifndef __GAVEL_SCAN_TEST_ARDUINO_H
#define __GAVEL_SCAN_TEST_ARDUINO_H

#include "../../GavelUtil/test/Arduino.h"

#include <cstdio>
#include <string>

using byte = uint8_t;

#define HEX 16

class String {
public:
  String(byte v, int base = 10) {
    char buf[16];
    if (base == HEX)
      std::snprintf(buf, sizeof(buf), "%x", v);
    else
      std::snprintf(buf, sizeof(buf), "%u", v);
    s_ = buf;
  }
  operator const char*() const { return s_.c_str(); }
  const char* c_str() const { return s_.c_str(); }

private:
  std::string s_;
};

#endif // __GAVEL_SCAN_TEST_ARDUINO_H
