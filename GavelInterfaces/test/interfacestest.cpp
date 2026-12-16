#include "../src/IGPIOBackend.h"
#include "../src/callback.h"
#include "../src/devicecmd.h"
#include "../src/digitalfile.h"
#include "../src/hardware.h"
#include "../src/imemory.h"
#include "../src/json_interface.h"
#include "../src/networkinterface.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

bool IGPIOBackend::start() {
  return true;
}

class MockStream : public Stream {
public:
  int available() override { return static_cast<int>(len_ - pos_); }
  int read() override { return (pos_ < len_) ? buf_[pos_++] : -1; }
  int peek() override { return (pos_ < len_) ? buf_[pos_] : -1; }
  size_t write(uint8_t c) override {
    if (len_ >= sizeof(buf_)) return 0;
    buf_[len_++] = c;
    return 1;
  }
  const char* str() {
    buf_[len_] = '\0';
    return reinterpret_cast<const char*>(buf_);
  }
  void set(const char* s) {
    len_ = strlen(s);
    memcpy(buf_, s, len_);
    pos_ = 0;
  }

private:
  uint8_t buf_[128] = {0};
  size_t len_ = 0;
  size_t pos_ = 0;
};

class MockJsonObj : public JsonInterface {
public:
  bool ok = false;
  JsonDocument createJson() override {
    JsonDocument doc;
    doc["ok"] = ok;
    return doc;
  }
  bool parseJson(JsonDocument& doc) override {
    ok = static_cast<bool>(doc["ok"]);
    return true;
  }
};

class MockDeviceCmd : public DeviceCmd {
public:
  bool uploaded = false;
  bool rebooted = false;
  bool upgraded = false;
  void upload(OutputInterface* /*terminal*/ = nullptr) override { uploaded = true; }
  void reboot(OutputInterface* /*terminal*/ = nullptr) override {
    rebooted = true;
    rebootCallBacks.trigger();
  }
  void upgrade(OutputInterface* /*terminal*/ = nullptr) override { upgraded = true; }
};

class MockGPIOBackend : public IGPIOBackend {
public:
  MockGPIOBackend(char* name, int idx) : IGPIOBackend(name, idx) {}
  void setAvailablePins(BackendPinSetup* /*pinsetup*/) override {}
  void setReservePins(BackendPinSetup* /*pinsetup*/) override {}
  bool setupInput(int /*pin*/) override { return true; }
  bool setupOutput(int /*pin*/) override { return true; }
  bool setupAdc(int /*pin*/, unsigned char /*bits*/ = 12) override { return true; }
  bool readDigital(int /*pin*/) const override { return state_; }
  void writeDigital(int /*pin*/, bool level) override { state_ = level; }
  unsigned int readAnalog(int /*pin*/) const override { return 1234; }
  bool isWorking() const override { return true; }

private:
  bool state_ = false;
};

int main() {
  // JsonInterface Stream & buffer create/parse
  MockJsonObj obj;
  obj.ok = true;
  MockStream stream;
  assert(obj.create(stream));
  assert(strcmp(stream.str(), "{\"ok\":true}") == 0);

  obj.ok = false;
  stream.set("{\"ok\":true}");
  assert(obj.parse(stream));
  assert(obj.ok);

  char badJson[] = "not_json";
  assert(!obj.parse(badJson, sizeof(badJson)));

  // DeviceCmd + Callback
  MockDeviceCmd dev;
  bool cbCalled = false;
  dev.rebootCallBacks.addCallback([&]() { cbCalled = true; });
  dev.upload();
  dev.upgrade();
  dev.reboot();
  assert(dev.uploaded && dev.upgraded && dev.rebooted && cbCalled);

  // IGPIOBackend
  char devName[] = "PicoGPIO";
  MockGPIOBackend gpio(devName, GPIO_DEVICE_CPU_BOARD);
  assert(strcmp(gpio.getDeviceName(), "PicoGPIO") == 0);
  assert(gpio.getDeviceIndex() == GPIO_DEVICE_CPU_BOARD);
  assert(gpio.isWorking());
  gpio.writeDigital(5, true);
  assert(gpio.readDigital(5));
  assert(gpio.readAnalog(26) == 1234);
  gpio.pwmConfigure(1, 1000, 50);
  gpio.toneStart(1, 440);
  gpio.toneStop(1);

  printf("interfacestest passed\n");
  return 0;
}
