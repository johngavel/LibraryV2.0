#ifndef __GAVEL_TASKMANAGER_TEST_TERMINAL_H
#define __GAVEL_TASKMANAGER_TEST_TERMINAL_H

#include <functional>
#include <string>
#include <vector>

enum TYPE { INFO, ERROR, HELP, PROMPT, PASSED };
enum COLOR { Cyan, Normal, Yellow, Magenta, Green };

namespace TerminalLibrary {
class OutputInterface {
public:
  std::vector<std::string> lines;
  std::string nextParam;
  bool hasParam = false;

  virtual void clearScreen() {}
  virtual void banner() {}
  virtual void prompt() {}
  virtual void print(TYPE, const char*) {}
  virtual void println(TYPE, const char* s = "") { lines.emplace_back(s ? s : ""); }
  virtual void println() { lines.emplace_back(""); }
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

inline TerminalCommand g_mock_term_cmd;
#define TERM_CMD (&g_mock_term_cmd)

#endif // __GAVEL_TASKMANAGER_TEST_TERMINAL_H
