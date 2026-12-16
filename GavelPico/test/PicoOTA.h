#ifndef __GAVEL_PICO_TEST_PICOOTA_H
#define __GAVEL_PICO_TEST_PICOOTA_H

#include <string>

struct MockPicoOTA {
  bool begun = false;
  bool committed = false;
  std::string file;
  void begin() { begun = true; }
  void addFile(const char* f) { file = f ? f : ""; }
  void commit() { committed = true; }
};
inline MockPicoOTA picoOTA;

#endif // __GAVEL_PICO_TEST_PICOOTA_H
