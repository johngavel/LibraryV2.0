#ifndef __GAVEL_PROGRAM_TEST_TERMINAL_H
#define __GAVEL_PROGRAM_TEST_TERMINAL_H

#include "Arduino.h"

#include <string>
#include <vector>

enum TYPE { INFO, ERROR };

class OutputInterface {
public:
  std::vector<std::string> lines;
  std::string current;
  void print(TYPE, const char* s) {
    if (s) current += s;
  }
  void println(TYPE, const char* s = "") {
    if (s) current += s;
    lines.push_back(current);
    current.clear();
  }
  void println() {
    lines.push_back(current);
    current.clear();
  }
  String getTerminalName() const { return String("TestTerminal"); }
};

#endif // __GAVEL_PROGRAM_TEST_TERMINAL_H
