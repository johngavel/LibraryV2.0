#ifndef __GAVEL_SERIALPORT_TEST_TERMINAL_H
#define __GAVEL_SERIALPORT_TEST_TERMINAL_H

#include "Arduino.h"

#include <string>

enum TYPE { INFO, ERROR };
class OutputInterface {
public:
  virtual ~OutputInterface() = default;
};
class TerminalCommand {};

class Terminal : public OutputInterface {
public:
  explicit Terminal(MockSerial* s) : serial_(s) {}
  void setup() { setupCalled = true; }
  void setColor(bool c) { color = c; }
  void setTerminalName(const char* n) { name = n ? n : ""; }
  void loop() { loopCount++; }

  MockSerial* serial_;
  bool setupCalled = false;
  bool color = false;
  std::string name;
  int loopCount = 0;
};

#endif // __GAVEL_SERIALPORT_TEST_TERMINAL_H
