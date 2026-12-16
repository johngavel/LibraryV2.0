#include "watchdog.h"

#include <Arduino.h>
#include <GavelUtil.h>

static char taskName[] = "Watchdog";

Watchdog::Watchdog(unsigned long timeout, unsigned long petCycle)
    : Task(taskName), watchdogTimeout(timeout), watchdogPetCycle(petCycle) {
  monitorCore[0] = true;
  monitorCore[1] = true;
};

static char resetReasonText[][24] = {"Unknown",  "Power On / Brownout", "Run pin",
                                     "Software", "Watchdog Timer",      "Debug reset"};
static void printResetReason(OutputInterface* __terminal) {
  if (!__terminal) return;
  unsigned char reason = rp2040.getResetReason();
  const size_t count = sizeof(resetReasonText) / sizeof(resetReasonText[0]);
  const char* text = (reason < count) ? resetReasonText[reason] : resetReasonText[0];
  __terminal->println(PASSED, "Reset Reason: ", text);
}

bool Watchdog::setupTask(OutputInterface* __terminal) {
  terminal = __terminal;
  printResetReason(terminal);
  if (monitorCore[0] || monitorCore[1]) {
    rp2040.wdt_begin(watchdogTimeout);
    setRefreshMilli(watchdogPetCycle);
    rp2040.wdt_reset();
    if (monitorCore[0])
      setCore(0);
    else
      setCore(1);
  } else {
    runTask(false);
    if (terminal) terminal->println(WARNING, "Watchdog Pet in Disabled.");
  }
  return true;
}

bool Watchdog::executeTask() {
  int currentCore = rp2040.cpuid();
  if (currentCore < 0 || currentCore >= CPU_CORES) return true;

  setRefreshMilli(watchdogPetCycle);
  if (monitorCore[currentCore]) { rp2040.wdt_reset(); }

  if (monitorCore[0] && monitorCore[1]) {
    setCore((currentCore == 0) ? 1 : 0);
  } else if (monitorCore[0]) {
    setCore(0);
  } else if (monitorCore[1]) {
    setCore(1);
  }
  return true;
}

void Watchdog::monitor(unsigned long core, bool monitor) {
  if (core < CPU_CORES) monitorCore[core] = monitor;
}
