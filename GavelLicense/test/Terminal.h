#ifndef __GAVEL_LICENSE_TEST_TERMINAL_H
#define __GAVEL_LICENSE_TEST_TERMINAL_H

#include <functional>
#include <string>
#include <vector>

enum TYPE { INFO, ERROR, HELP, PROMPT, PASSED };
enum COLOR { Cyan, Normal, Yellow };

namespace TerminalLibrary {
class OutputInterface {
public:
  std::vector<std::string> lines;
  std::string nextParam;
  bool hasParam = false;

  virtual void print(TYPE, const char*) {}
  virtual void println(TYPE, const char* s = "", const char* s2 = "") {
    std::string line = s ? s : "";
    if (s2) line += s2;
    lines.push_back(line);
  }
  virtual void println() { lines.emplace_back(""); }
  virtual void prompt() {}
  virtual void invalidParameter() { lines.emplace_back("INVALID_PARAM"); }
  virtual char* readParameter() {
    if (!hasParam) return nullptr;
    hasParam = false;
    return const_cast<char*>(nextParam.c_str());
  }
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

#endif // __GAVEL_LICENSE_TEST_TERMINAL_H
