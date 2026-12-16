#ifndef __GAVEL_LICENSE_TEST_ASCIITABLE_H
#define __GAVEL_LICENSE_TEST_ASCIITABLE_H

#include "Terminal.h"

#include <string>
#include <vector>

class AsciiTable {
public:
  explicit AsciiTable(OutputInterface* t) : term_(t) {}
  void addColumn(COLOR, const char*, int) {}
  void printData(const char* a, const char* b, const char* c) {
    if (term_) {
      std::string s = std::string(a ? a : "") + "|" + (b ? b : "") + "|" + (c ? c : "");
      term_->lines.push_back(s);
    }
  }
  void printDone(const char* title) {
    if (term_ && title) term_->lines.push_back(title);
  }

private:
  OutputInterface* term_;
};

#endif // __GAVEL_LICENSE_TEST_ASCIITABLE_H
