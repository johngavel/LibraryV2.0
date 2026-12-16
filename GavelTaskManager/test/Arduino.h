#ifndef __GAVEL_TASKMANAGER_TEST_ARDUINO_H
#define __GAVEL_TASKMANAGER_TEST_ARDUINO_H

#include "../../GavelUtil/test/Arduino.h"

struct RP2040Mock {
  int core = 0;
  int cpuid() const { return core; }
};
inline RP2040Mock rp2040;

inline unsigned long g_last_delay_ms = 0;
inline void delay(unsigned long ms) {
  g_last_delay_ms = ms;
}

#endif // __GAVEL_TASKMANAGER_TEST_ARDUINO_H
