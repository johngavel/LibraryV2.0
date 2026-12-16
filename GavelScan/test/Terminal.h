#ifndef __GAVEL_SCAN_TEST_TERMINAL_H
#define __GAVEL_SCAN_TEST_TERMINAL_H

#include <functional>
#include <string>
#include <vector>

enum TYPE { INFO, ERROR, WARNING };

namespace TerminalLibrary {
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
  void prompt() {}
};
} // namespace TerminalLibrary

using OutputInterface = TerminalLibrary::OutputInterface;

class TerminalCommand {
public:
  struct Entry {
    std::string cmd;
    std::function<void(OutputInterface*)> fn;
  };
  std::vector<Entry> cmds;
  void addCmd(const char* cmd, const char*, const char*, std::function<void(OutputInterface*)> fn) {
    cmds.push_back({cmd ? cmd : "", fn});
  }
};

#endif // __GAVEL_SCAN_TEST_TERMINAL_H
