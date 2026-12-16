#ifndef __GAVEL_GPIO_TEST_ASCIITABLE_H
#define __GAVEL_GPIO_TEST_ASCIITABLE_H

#include "Terminal.h"

#include <string>

class AsciiTable {
public:
  explicit AsciiTable(OutputInterface* t) : term_(t) {}
  void addColumn(COLOR, const char*, int) {}
  void printHeader() {}
  template <typename... Args> void printData(Args... args) {
    if (!term_) return;
    std::string row;
    ((row += (args ? std::string(args) : "") + "|"), ...);
    term_->lines.push_back(row);
  }
  void printDone(const char* title) {
    if (term_ && title) term_->lines.push_back(title);
  }

private:
  OutputInterface* term_;
};

#endif // __GAVEL_GPIO_TEST_ASCIITABLE_H
