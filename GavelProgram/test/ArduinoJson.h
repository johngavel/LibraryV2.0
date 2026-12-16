#ifndef __GAVEL_PROGRAM_TEST_ARDUINOJSON_H
#define __GAVEL_PROGRAM_TEST_ARDUINOJSON_H

#include "../../GavelInterfaces/test/ArduinoJson.h"
#include "Arduino.h"

inline JsonValue& assignString(JsonValue& v, const String& s) {
  v = s.c_str();
  return v;
}

#endif // __GAVEL_PROGRAM_TEST_ARDUINOJSON_H
