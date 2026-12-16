#include "../src/hardware.h"

#include <assert.h>
#include <deque>
#include <stdio.h>
#include <string.h>

class MockHardware : public Hardware {
public:
  MockHardware(const char* name, bool working) : Hardware(name), working_(working) {}
  bool isWorking() const override { return working_; }
  void setWorking(bool w) { working_ = w; }

private:
  bool working_;
};

static void test_hardware_list_basic_and_capacity() {
  HardwareList list;
  assert(list.empty());
  assert(!list.full());
  assert(list.size() == 0);
  assert(list[0] == nullptr);

  // Null add rejected
  assert(!list.add(nullptr));
  assert(list.empty());

  MockHardware hw1("Sensor1", true);
  MockHardware hw2("Sensor2", false);
  assert(list.add(&hw1));
  assert(list.add(&hw2));
  assert(!list.empty());
  assert(list.size() == 2);
  assert(list[0] == &hw1);
  assert(list[1] == &hw2);
  assert(list[2] == nullptr);
  assert(strcmp(list[0]->getName(), "Sensor1") == 0);
  assert(list[0]->isWorking());
  assert(!list[1]->isWorking());

  // Fill to MAX_HARDWARE
  std::deque<MockHardware> extras;
  for (unsigned int i = 2; i < HardwareList::MAX_HARDWARE; ++i) {
    extras.emplace_back("Extra", true);
    assert(list.add(&extras.back()));
  }
  assert(list.full());
  assert(list.size() == HardwareList::MAX_HARDWARE);

  MockHardware overflow("Overflow", true);
  assert(!list.add(&overflow));
}

static void test_hardware_list_json() {
  HardwareList list;
  MockHardware hw1("ADC", true);
  MockHardware hw2("DAC", false);
  list.add(&hw1);
  list.add(&hw2);

  JsonDocument doc = list.createJson();
  assert(static_cast<int>(doc["numberhw"]) == 2);

  char buf[256] = {0};
  assert(list.create(buf, sizeof(buf)));
  assert(strstr(buf, "\"numberhw\":2") != nullptr);
  assert(strstr(buf, "\"hwname\":\"ADC\"") != nullptr);
  assert(strstr(buf, "\"hwstatus\":false") != nullptr);
  assert(!list.parseJson(doc));
}

int main() {
  test_hardware_list_basic_and_capacity();
  test_hardware_list_json();

  printf("hardwaretest passed\n");
  return 0;
}
