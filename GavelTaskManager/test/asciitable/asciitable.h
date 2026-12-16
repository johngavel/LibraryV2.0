#ifndef __GAVEL_TASKMANAGER_TEST_ASCIITABLE_H
#define __GAVEL_TASKMANAGER_TEST_ASCIITABLE_H

#include "Terminal.h"

#include <string>

class AsciiTable {
public:
  explicit AsciiTable(OutputInterface* t) : term_(t) {}
  void addColumn(COLOR, const char*, int) {}
  void printHeader() {}
  void printData(const char* a, const char* b, const char* c, const char*, const char*, const char*, const char*,
                 const char*) {
    if (term_) { term_->lines.push_back(std::string(a ? a : "") + "|" + (b ? b : "") + "|" + (c ? c : "")); }
  }
  void printDone(const char* title) {
    if (term_ && title) term_->lines.push_back(title);
  }

private:
  OutputInterface* term_;
};

#endif // __GAVEL_TASKMANAGER_TEST_ASCIITABLE_H
