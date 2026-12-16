#ifndef __GAVEL_GPIO_TEST_TERMINAL_H
#define __GAVEL_GPIO_TEST_TERMINAL_H

#include <functional>
#include <string>
#include <vector>

enum TYPE { INFO, ERROR, HELP, PROMPT, PASSED };
enum COLOR { Cyan, Normal, Yellow, Magenta, Green, Blue };

namespace TerminalLibrary {
class OutputInterface {
public:
  std::vector<std::string> lines;
  std::vector<std::string> params;
  size_t paramIdx = 0;

  virtual void print(TYPE, const char*) {}
  virtual void println(TYPE, const char* s = "") { lines.emplace_back(s ? s : ""); }
  virtual void println() { lines.emplace_back(""); }
  virtual void prompt() {}
  virtual void invalidParameter() { lines.emplace_back("INVALID_PARAM"); }
  virtual char* readParameter() {
    if (paramIdx >= params.size()) return nullptr;
    return const_cast<char*>(params[paramIdx++].c_str());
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

#endif // __GAVEL_GPIO_TEST_TERMINAL_H
