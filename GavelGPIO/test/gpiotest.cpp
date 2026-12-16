#include "../../GavelTask/src/taskclass.cpp"
#include "../../GavelUtil/src/datastructure.cpp"
#include "../../GavelUtil/src/lock.cpp"
#include "../../GavelUtil/src/stringutils.cpp"
#include "../../GavelUtil/src/timer.cpp"
#include "../src/gpio_manager.cpp"
#include "../src/gpio_pin.cpp"
#include "../src/gpio_types.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned long g_micros = 0;
static unsigned long g_millis = 0;
unsigned long micros() {
  return g_micros;
}
unsigned long millis() {
  return g_millis;
}
bool IGPIOBackend::start() {
  return true;
}

class MockGPIOBackend : public IGPIOBackend {
public:
  MockGPIOBackend(char* name, int idx) : IGPIOBackend(name, idx) {}
  void setAvailablePins(BackendPinSetup* ps) override {
    if (ps) {
      ps->addAvailablePin(getDeviceIndex(), 0);
      ps->addAvailablePin(getDeviceIndex(), 2);
      ps->addAvailablePin(getDeviceIndex(), 3);
      ps->addAvailablePin(getDeviceIndex(), 4);
      ps->addAvailablePin(getDeviceIndex(), 26);
    }
  }
  void setReservePins(BackendPinSetup* ps) override {
    if (ps) ps->addReservePin(getDeviceIndex(), 0, "UART0 TX");
  }
  bool setupInput(int pin) override {
    modes[pin] = 1;
    return true;
  }
  bool setupOutput(int pin) override {
    modes[pin] = 2;
    return true;
  }
  bool setupAdc(int pin, unsigned char /*bits*/ = 12) override {
    modes[pin] = 3;
    return true;
  }
  bool readDigital(int pin) const override { return levels[pin]; }
  void writeDigital(int pin, bool level) override { levels[pin] = level; }
  unsigned int readAnalog(int pin) const override { return analogs[pin]; }
  void pwmConfigure(int pin, unsigned long freqHz, unsigned int dutyPct) override {
    lastPwmPin = pin;
    lastPwmFreq = freqHz;
    lastPwmDuty = dutyPct;
  }
  void toneStart(int pin, unsigned long freqHz) override {
    lastTonePin = pin;
    lastToneFreq = freqHz;
  }
  void toneStop(int pin) override { lastToneStopPin = pin; }
  bool isWorking() const override { return true; }

  int modes[64] = {0};
  bool levels[64] = {false};
  unsigned int analogs[64] = {0};
  int lastPwmPin = -1;
  unsigned long lastPwmFreq = 0;
  unsigned int lastPwmDuty = 0;
  int lastTonePin = -1;
  unsigned long lastToneFreq = 0;
  int lastToneStopPin = -1;
};

static void test_gpio_types_strings() {
  assert(strcmp(gpioTypeToString(Input), "Input") == 0);
  assert(strcmp(gpioTypeToString(Output), "Output") == 0);
  assert(strcmp(gpioTypeToString(Led), "Led") == 0);
  assert(strcmp(gpioTypeToString(Button), "Button") == 0);
  assert(strcmp(gpioTypeToString(Pulse), "Pulse") == 0);
  assert(strcmp(gpioTypeToString(Pwm), "Pwm") == 0);
  assert(strcmp(gpioTypeToString(Tone), "Tone") == 0);
  assert(strcmp(gpioTypeToString(Adc), "Adc") == 0);
  assert(strcmp(gpioTypeToString(Reserved), "Reserved") == 0);
  assert(strcmp(gpioTypeToString(Available), "Available") == 0);

  assert(strcmp(gpioLedPolarityToString(Polarity::Sink), "Sink") == 0);
  assert(strcmp(gpioLedPolarityToString(Polarity::Source), "Source") == 0);
}

static void test_gpio_pin_and_manager() {
  char devName[] = "MockCPU";
  MockGPIOBackend backend(devName, GPIO_DEVICE_CPU_BOARD);
  GPIOManager mgr;

  assert(mgr.addDevice(&backend) == &backend);

  // Reserved pin (0) cannot be overridden by addPin
  assert(mgr.find(GPIO_DEVICE_CPU_BOARD, 0) != nullptr);
  assert(mgr.find(GPIO_DEVICE_CPU_BOARD, 0)->type() == Reserved);
  assert(mgr.addPin(GPIO_DEVICE_CPU_BOARD, 0, 1, Output, "Bad")->type() == Reserved);

  // Available pin (2) can be configured as Output, (3) as Led Sink, (4) as Button, (26) as Adc
  GPIOPin* outPin = mgr.addPin(GPIO_DEVICE_CPU_BOARD, 2, 1, Output, "Relay");
  GPIOPin* ledPin = mgr.addPin(GPIO_DEVICE_CPU_BOARD, 3, 1, Led, "StatusLED", Polarity::Sink);
  GPIOPin* btnPin = mgr.addPin(GPIO_DEVICE_CPU_BOARD, 4, 1, Button, "UserBtn");
  GPIOPin* adcPin = mgr.addPin(GPIO_DEVICE_CPU_BOARD, 26, 0, Adc, "TempADC");
  assert(outPin && ledPin && btnPin && adcPin);

  assert(mgr.find(Output, 1) == outPin);
  assert(mgr.find(Led, 1) == ledPin);
  assert(mgr.find(Button, 1) == btnPin);
  assert(mgr.find(Adc, 0) == adcPin);

  OutputInterface term;
  assert(mgr.setupTask(&term));

  // Output set/get
  outPin->set(true);
  assert(backend.levels[2] == true);
  assert(outPin->get() == true);

  // Sink LED inverts physical level
  ledPin->set(true);
  assert(backend.levels[3] == false);
  ledPin->set(false);
  assert(backend.levels[3] == true);

  // ADC value
  backend.analogs[26] = 2048;
  assert(adcPin->value() == 2048);

  // Button debounce + latch (latches on release after DEBOUNCE_TIMER)
  g_micros = 100000;
  backend.levels[4] = true;
  mgr.executeTask();
  g_micros += 60000; // > DEBOUNCE_TIMER (50ms)
  backend.levels[4] = false;
  mgr.executeTask();
  assert(btnPin->buttonPressed() == true);
  assert(btnPin->buttonPressed() == false); // latched read clears

  // Terminal commands registration and gpioTable
  TerminalCommand cmd;
  mgr.addCmd(&cmd);
  assert(cmd.cmds.size() >= 4);
  mgr.gpioTable(&term);
  mgr.gpioTableStatus(&term);
  assert(!term.lines.empty());
}

int main() {
  test_gpio_types_strings();
  test_gpio_pin_and_manager();

  printf("gpiotest passed\n");
  return 0;
}
