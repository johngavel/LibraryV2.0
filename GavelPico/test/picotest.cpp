#include "../../GavelTask/src/taskclass.cpp"
#include "../../GavelUtil/src/lock.cpp"
#include "../../GavelUtil/src/timer.cpp"
#include "../src/dailyreboot.h"
#include "../src/picobackend.cpp"
#include "../src/picocmd.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <vector>

static unsigned long g_micros = 0;
unsigned long micros() {
  return g_micros;
}
bool IGPIOBackend::start() {
  return true;
}

class MockPinSetup : public BackendPinSetup {
public:
  std::vector<int> avail;
  std::vector<int> reserved;
  bool addReservePin(unsigned int, int pin, const char*) override {
    reserved.push_back(pin);
    return true;
  }
  bool addAvailablePin(unsigned int, int pin) override {
    avail.push_back(pin);
    return true;
  }
};

static void test_pico_command() {
  PicoCommand cmd;
  OutputInterface term;
  int cbCount = 0;
  cmd.rebootCallBacks.addCallback([&]() { cbCount++; });

  cmd.reboot(&term);
  assert(rp2040.rebootCount == 1);
  assert(cbCount == 1);

  cmd.upload(&term);
  assert(rp2040.bootloaderCount == 1);
  assert(cbCount == 2);

  cmd.upgrade(&term);
  assert(picoOTA.begun && picoOTA.committed);
  assert(picoOTA.file == "pico.bin");
  assert(LittleFS.endCount == 1);
  assert(rp2040.rebootCount == 2);
  assert(cbCount == 3);
}

static void test_reboot_task() {
  g_micros = 0;
  RebootTask rt;
  PicoCommand cmd;
  rt.configure(&cmd);
  assert(rt.setupTask(nullptr));
  assert(rt.getRefreshRate() == 60UL * 1000000UL);

  int before = rp2040.rebootCount;
  assert(rt.executeTask());
  assert(rp2040.rebootCount == before); // 24h not elapsed yet

  // Advance 24 hours in 1-hour steps (Timer caps single jump at 1 hour)
  for (int h = 0; h < 24; ++h) {
    g_micros += 3600UL * 1000000UL;
    rt.executeTask();
  }
  assert(rp2040.rebootCount == before + 1);
}

static void test_rp2040_backend() {
  RP2040Backend backend;
  assert(backend.start());
  assert(backend.isWorking());
  assert(backend.getDeviceIndex() == GPIO_DEVICE_CPU_BOARD);

  MockPinSetup ps;
  backend.setAvailablePins(&ps);
  backend.setReservePins(&ps);
  assert(!ps.avail.empty());

  assert(backend.setupInput(2));
  assert(g_pin_hw.modes[2] == INPUT);
  assert(backend.setupOutput(3));
  assert(g_pin_hw.modes[3] == OUTPUT);
  assert(backend.setupAdc(26, 12));
  assert(g_pin_hw.adcBits == 12);

  backend.writeDigital(3, true);
  assert(backend.readDigital(3) == true);
  g_pin_hw.analogs[26] = 3333;
  assert(backend.readAnalog(26) == 3333);

  backend.pwmConfigure(4, 1000, 75);
  assert(g_pin_hw.pwmFreq == 1000);
  assert(g_pin_hw.pwmRange == 100);
  assert(g_pin_hw.pwmVal[4] == 75);

  backend.toneStart(5, 440);
  assert(g_pin_hw.toneFreq[5] == 440);
  backend.toneStop(5);
  assert(g_pin_hw.toneStopCount == 1);
}

int main() {
  test_pico_command();
  test_reboot_task();
  test_rp2040_backend();

  printf("picotest passed\n");
  return 0;
}
