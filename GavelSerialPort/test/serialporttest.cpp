#include "../src/serialport.cpp"

#include "../../GavelTask/src/taskclass.cpp"
#include "../../GavelUtil/src/lock.cpp"
#include "../../GavelUtil/src/timer.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <utility>
#include <vector>

unsigned long micros() {
  return 0;
}

class MockPinSetup : public BackendPinSetup {
public:
  struct Reserved {
    unsigned int dev;
    int pin;
    std::string note;
  };
  std::vector<Reserved> pins;
  bool addReservePin(unsigned int deviceIdx, int pin, const char* note) override {
    pins.push_back({deviceIdx, pin, note ? note : ""});
    return true;
  }
  bool addAvailablePin(unsigned int, int) override { return true; }
};

int main() {
  SerialPort sp;
  assert(strcmp(sp.getName(), "SerialPort") == 0);
  assert(sp.getMainSerialPort() == nullptr);
  assert(sp.getSerial1Terminal() == nullptr);
  assert(sp.getUSBSerialTerminal() == nullptr);

  assert(sp.setupTask(nullptr));
  assert(sp.getRefreshRate() == 10000);

  // Reserve pins before configuring Serial1 does nothing
  MockPinSetup ps;
  sp.reservePins(&ps);
  assert(ps.pins.empty());

  // Configure USB Serial
  sp.configureUSBSerial();
  assert(Serial.begun);
  assert(sp.getUSBSerialTerminal() != nullptr);
  assert(sp.getMainSerialPort() == sp.getUSBSerialTerminal());

  // Configure Serial1 (takes precedence in getMainSerialPort)
  sp.configureSerial1(0, 1);
  assert(Serial1.begun);
  assert(Serial1.baud == 115200);
  assert(Serial1.txPin == 0 && Serial1.rxPin == 1);
  assert(sp.getSerial1Terminal() != nullptr);
  assert(sp.getMainSerialPort() == sp.getSerial1Terminal());

  // Reserve pins after Serial1 configured
  sp.reservePins(&ps);
  assert(ps.pins.size() == 2);
  assert(ps.pins[0].dev == GPIO_DEVICE_CPU_BOARD && ps.pins[0].pin == 0);
  assert(ps.pins[1].dev == GPIO_DEVICE_CPU_BOARD && ps.pins[1].pin == 1);

  // executeTask loops both terminals
  assert(sp.executeTask());
  Terminal* t1 = static_cast<Terminal*>(sp.getSerial1Terminal());
  Terminal* tUSB = static_cast<Terminal*>(sp.getUSBSerialTerminal());
  assert(t1->loopCount == 1);
  assert(tUSB->loopCount == 1);

  printf("serialporttest passed\n");
  return 0;
}
