#ifndef __GAVEL_INTERFACES_TEST_UTIL_H
#define __GAVEL_INTERFACES_TEST_UTIL_H

#include <cstring>

inline char* getMacString(unsigned char* /*mac*/, char* buffer, unsigned long /*size*/) {
  return buffer;
}

class Mutex {};

class IdGenerator {
public:
  explicit IdGenerator(unsigned short start) : next_(start) {}
  unsigned short generateId() { return next_++; }

private:
  unsigned short next_;
};

inline IdGenerator& hardwareID() {
  static IdGenerator g(3000);
  return g;
}

inline IdGenerator& memoryID() {
  static IdGenerator g(2000);
  return g;
}

class Identifiable {
public:
  Identifiable() : id(5) { std::strcpy(name, "default"); }
  explicit Identifiable(IdGenerator& gen, const char* nm) : id(gen.generateId()) {
    std::memset(name, 0, sizeof(name));
    if (nm) std::strncpy(name, nm, sizeof(name) - 1);
  }

  Identifiable(const Identifiable&) = delete;
  Identifiable& operator=(const Identifiable&) = delete;

  unsigned short getId() const { return id; }
  const char* getName() const { return name; }

protected:
  unsigned short id;
  char name[20];
};

#endif // __GAVEL_INTERFACES_TEST_UTIL_H
