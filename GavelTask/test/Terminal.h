#ifndef __GAVEL_TASK_TEST_TERMINAL_H
#define __GAVEL_TASK_TEST_TERMINAL_H

enum TYPE { INFO, ERROR };
class OutputInterface {
public:
  virtual void print(TYPE, const char*) {}
  virtual void println(TYPE, const char*) {}
};
class TerminalCommand {};

#endif // __GAVEL_TASK_TEST_TERMINAL_H
