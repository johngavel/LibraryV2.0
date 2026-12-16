#ifndef __GAVEL_PROGRAM_TEST_GAVELINTERFACES_H
#define __GAVEL_PROGRAM_TEST_GAVELINTERFACES_H

#include "ArduinoJson.h"
#include "GavelUtil.h"
#include "Terminal.h"

#include <cstddef>

class JsonInterface {
public:
  virtual JsonDocument createJson() = 0;
  virtual bool parseJson(JsonDocument& doc) = 0;
};

class IMemory : public Identifiable, public JsonInterface {
public:
  IMemory(const char* name) : Identifiable(memoryID(), name) {}
  virtual ~IMemory() = default;
  virtual const unsigned char& operator[](std::size_t index) const = 0;
  virtual unsigned char& operator[](std::size_t index) = 0;
  virtual std::size_t size() const noexcept = 0;
  virtual void initMemory() = 0;
  virtual void printData(OutputInterface* terminal) = 0;
  virtual void updateExternal() = 0;
};

#endif // __GAVEL_PROGRAM_TEST_GAVELINTERFACES_H
