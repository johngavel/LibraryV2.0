#ifndef __GAVEL_PICO_TEST_TERMINAL_H
#define __GAVEL_PICO_TEST_TERMINAL_H

#include <string>
#include <vector>

enum TYPE { INFO, ERROR, WARNING, PASSED };

class OutputInterface {
public:
  std::vector<std::string> lines;
  void print(TYPE, const char*) {}
  void println(TYPE, const char* s = "") { lines.emplace_back(s ? s : ""); }
};
class TerminalCommand {};

#endif // __GAVEL_PICO_TEST_TERMINAL_H
