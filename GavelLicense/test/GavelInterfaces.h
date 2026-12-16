#ifndef __GAVEL_LICENSE_TEST_GAVELINTERFACES_H
#define __GAVEL_LICENSE_TEST_GAVELINTERFACES_H
#include "ArduinoJson.h"
#include "Terminal.h"

class BackendPinSetup;
class JsonInterface {
public:
  virtual JsonDocument createJson() = 0;
  virtual bool parseJson(JsonDocument& doc) = 0;
};
#endif // __GAVEL_LICENSE_TEST_GAVELINTERFACES_H
