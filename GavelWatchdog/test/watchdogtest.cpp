#include "../src/watchdog.cpp"

#include "../../GavelTask/src/taskclass.cpp"
#include "../../GavelUtil/src/lock.cpp"
#include "../../GavelUtil/src/timer.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>

unsigned long micros() {
  return 0;
}

int main() {
  // Both cores monitored
  rp2040.resetReason = 4; // Watchdog Timer
  rp2040.wdtBeginCount = 0;
  rp2040.wdtResetCount = 0;

  Watchdog wdt(5000, 500);
  assert(strcmp(wdt.getName(), "Watchdog") == 0);

  OutputInterface term;
  assert(wdt.setupTask(&term));
  assert(rp2040.wdtBeginCount == 1);
  assert(rp2040.wdtTimeout == 5000);
  assert(rp2040.wdtResetCount == 1);
  assert(wdt.getRefreshMilli() == 500);
  assert(wdt.getCore() == 0);
  assert(wdt.runTask());
  assert(!term.lines.empty());
  assert(term.lines[0].find("Watchdog Timer") != std::string::npos);

  // Core 0 -> resets WDT and hands off to Core 1
  rp2040.core = 0;
  assert(wdt.executeTask());
  assert(rp2040.wdtResetCount == 2);
  assert(wdt.getCore() == 1);

  // Core 1 -> resets WDT and hands off to Core 0
  rp2040.core = 1;
  assert(wdt.executeTask());
  assert(rp2040.wdtResetCount == 3);
  assert(wdt.getCore() == 0);

  // Disable core 0 monitoring -> stays on core 1
  wdt.monitor(0, false);
  rp2040.core = 0;
  assert(wdt.executeTask());
  assert(rp2040.wdtResetCount == 3); // did not reset on unmonitored core 0
  assert(wdt.getCore() == 1);

  // Both cores disabled -> setupTask disables runTask
  Watchdog wdtOff;
  wdtOff.monitor(0, false);
  wdtOff.monitor(1, false);
  term.lines.clear();
  assert(wdtOff.setupTask(&term));
  assert(!wdtOff.runTask());
  assert(term.lines.size() >= 2);
  assert(term.lines[1].find("Disabled") != std::string::npos);

  printf("watchdogtest passed\n");
  return 0;
}
