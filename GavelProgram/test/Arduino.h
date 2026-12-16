#ifndef __GAVEL_PROGRAM_TEST_ARDUINO_H
#define __GAVEL_PROGRAM_TEST_ARDUINO_H

#define ARDUINO_RASPBERRY_PI_PICO
#include "../../GavelUtil/test/Arduino.h"

#include <string>

class String {
public:
  String() = default;
  String(const char* s) : s_(s ? s : "") {}
  String(unsigned char v) : s_(std::to_string(v)) {}
  String(unsigned long v) : s_(std::to_string(v)) {}
  String(const std::string& s) : s_(s) {}
  String operator+(const char* rhs) const { return String(s_ + (rhs ? rhs : "")); }
  String operator+(const String& rhs) const { return String(s_ + rhs.s_); }
  const char* c_str() const { return s_.c_str(); }
  operator const char*() const { return s_.c_str(); }

private:
  std::string s_;
};

struct RP2040Mock {
  unsigned long f_cpu() const { return 133000000UL; }
  int getUsedHeap() const { return 50000; }
  int getTotalHeap() const { return 200000; }
};
inline RP2040Mock rp2040;

inline float analogReadTemp() {
  return 25.0f;
}

#endif // __GAVEL_PROGRAM_TEST_ARDUINO_H
