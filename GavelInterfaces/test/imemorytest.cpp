#include "../src/imemory.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

class MockMemory : public IMemory {
public:
  MockMemory() : IMemory("TestMem") { std::memset(buf_, 0, sizeof(buf_)); }
  const unsigned char& operator[](std::size_t index) const override { return buf_[index]; }
  unsigned char& operator[](std::size_t index) override { return buf_[index]; }
  std::size_t size() const noexcept override { return sizeof(buf_); }
  void initMemory() override {
    buf_[0] = 0xAA;
    buf_[1] = 0x55;
    externalUpdated = false;
  }
  void printData(OutputInterface* /*terminal*/) override {}
  void updateExternal() override { externalUpdated = true; }
  JsonDocument createJson() override {
    JsonDocument doc;
    doc["val"] = static_cast<int>(buf_[0]);
    return doc;
  }
  bool parseJson(JsonDocument& doc) override {
    buf_[0] = static_cast<unsigned char>(static_cast<int>(doc["val"]));
    return true;
  }
  bool externalUpdated = false;

private:
  unsigned char buf_[8];
};

int main() {
  MockMemory mem;
  assert(strcmp(mem.getName(), "TestMem") == 0);
  assert(mem.size() == 8);
  assert(!mem.getInternal());

  mem.initMemory();
  const MockMemory& cmem = mem;
  assert(cmem[0] == 0xAA);
  assert(cmem[1] == 0x55);

  mem[2] = 0x7F;
  assert(cmem[2] == 0x7F);

  mem.setInternal(true);
  assert(mem.getInternal());
  mem.updateExternal();
  assert(mem.externalUpdated);

  char jsonBuf[64] = {0};
  assert(mem.create(jsonBuf, sizeof(jsonBuf)));
  assert(strstr(jsonBuf, "\"val\":170") != nullptr);

  char inJson[] = "{\"val\":42}";
  assert(mem.parse(inJson, sizeof(inJson)));
  assert(mem[0] == 42);

  printf("imemorytest passed\n");
  return 0;
}
