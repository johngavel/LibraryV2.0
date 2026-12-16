#ifndef __GAVEL_WATCHDOG_TEST_ARDUINO_H
#define __GAVEL_WATCHDOG_TEST_ARDUINO_H

#include "../../GavelUtil/test/Arduino.h"

struct RP2040Mock {
  int core = 0;
  unsigned char resetReason = 1;
  unsigned long wdtTimeout = 0;
  int wdtBeginCount = 0;
  int wdtResetCount = 0;

  int cpuid() const { return core; }
  unsigned char getResetReason() const { return resetReason; }
  void wdt_begin(unsigned long t) {
    wdtTimeout = t;
    wdtBeginCount++;
  }
  void wdt_reset() { wdtResetCount++; }
};

inline RP2040Mock rp2040;

#endif // __GAVEL_WATCHDOG_TEST_ARDUINO_H
