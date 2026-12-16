#ifndef __GAVEL_UTIL_TEST_ARDUINO_H
#define __GAVEL_UTIL_TEST_ARDUINO_H

// Arduino.h (shim for desktop builds)
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

unsigned long micros(); // provided by the test harness

#ifndef min
template <typename T> inline T min(T a, T b) {
  return (a < b) ? a : b;
}
#endif

#ifndef max
template <typename T> inline T max(T a, T b) {
  return (a > b) ? a : b;
}
#endif

class Stream {
public:
  virtual ~Stream() = default;
  virtual int available() = 0;
  virtual int read() = 0;
  virtual int peek() = 0;
  virtual size_t write(uint8_t) = 0;
  virtual size_t write(const uint8_t* buffer, size_t size) {
    size_t n = 0;
    while (size--) {
      if (write(*buffer++))
        n++;
      else
        break;
    }
    return n;
  }
};

#endif // __GAVEL_UTIL_TEST_ARDUINO_H
