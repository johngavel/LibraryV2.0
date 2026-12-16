#ifndef __GAVEL_INTERFACES_TEST_CLIENT_H
#define __GAVEL_INTERFACES_TEST_CLIENT_H

#include "Arduino.h"

class Client : public Stream {
public:
  virtual ~Client() = default;
  virtual int connect(const char* /*host*/, uint16_t /*port*/) { return 0; }
  virtual void stop() {}
  virtual uint8_t connected() { return 0; }
};

#endif // __GAVEL_INTERFACES_TEST_CLIENT_H
