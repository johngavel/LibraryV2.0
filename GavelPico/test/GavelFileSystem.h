#ifndef __GAVEL_PICO_TEST_GAVELFILESYSTEM_H
#define __GAVEL_PICO_TEST_GAVELFILESYSTEM_H

struct MockLittleFS {
  int endCount = 0;
  void end() { endCount++; }
};
inline MockLittleFS LittleFS;

#endif // __GAVEL_PICO_TEST_GAVELFILESYSTEM_H
