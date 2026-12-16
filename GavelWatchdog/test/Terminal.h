#ifndef __GAVEL_WATCHDOG_TEST_TERMINAL_H
#define __GAVEL_WATCHDOG_TEST_TERMINAL_H

#include <string>
#include <vector>

enum TYPE { INFO, ERROR, WARNING, PASSED };

class OutputInterface {
public:
  std::vector<std::string> lines;
  void println(TYPE, const char* s1 = "", const char* s2 = "") {
    std::string msg = s1 ? s1 : "";
    if (s2) msg += s2;
    lines.push_back(msg);
  }
};
class TerminalCommand {};

#endif // __GAVEL_WATCHDOG_TEST_TERMINAL_H
