#ifndef __GAVEL_PICO_TEST_ARDUINO_H
#define __GAVEL_PICO_TEST_ARDUINO_H

#define ARDUINO_RASPBERRY_PI_PICO
#include "../../GavelUtil/test/Arduino.h"

#define INPUT 0
#define OUTPUT 1
#define LED_BUILTIN 25

struct RP2040Mock {
  int rebootCount = 0;
  int bootloaderCount = 0;
  void reboot() { rebootCount++; }
  void rebootToBootloader() { bootloaderCount++; }
};
inline RP2040Mock rp2040;

struct PinHwMock {
  int modes[64] = {0};
  bool levels[64] = {false};
  unsigned int analogs[64] = {0};
  unsigned char adcBits = 0;
  unsigned long pwmFreq = 0;
  unsigned int pwmRange = 0;
  unsigned int pwmVal[64] = {0};
  unsigned long toneFreq[64] = {0};
  int toneStopCount = 0;
};
inline PinHwMock g_pin_hw;

inline void delay(unsigned long) {}
inline void pinMode(int pin, int mode) {
  if (pin >= 0 && pin < 64) g_pin_hw.modes[pin] = mode;
}
inline bool digitalRead(int pin) {
  return (pin >= 0 && pin < 64) ? g_pin_hw.levels[pin] : false;
}
inline void digitalWrite(int pin, bool val) {
  if (pin >= 0 && pin < 64) g_pin_hw.levels[pin] = val;
}
inline unsigned int analogRead(int pin) {
  return (pin >= 0 && pin < 64) ? g_pin_hw.analogs[pin] : 0;
}
inline void analogReadResolution(unsigned char bits) {
  g_pin_hw.adcBits = bits;
}
inline void analogWriteFreq(unsigned long freq) {
  g_pin_hw.pwmFreq = freq;
}
inline void analogWriteRange(unsigned int range) {
  g_pin_hw.pwmRange = range;
}
inline void analogWrite(int pin, unsigned int val) {
  if (pin >= 0 && pin < 64) g_pin_hw.pwmVal[pin] = val;
}
inline void tone(int pin, unsigned long freq) {
  if (pin >= 0 && pin < 64) g_pin_hw.toneFreq[pin] = freq;
}
inline void noTone(int) {
  g_pin_hw.toneStopCount++;
}

#endif // __GAVEL_PICO_TEST_ARDUINO_H
