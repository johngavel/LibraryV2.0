#include "../src/scan.cpp"

#include "../../GavelTask/src/taskclass.cpp"
#include "../../GavelUtil/src/lock.cpp"
#include "../../GavelUtil/src/timer.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>

unsigned long micros() {
  return 0;
}

class MockPinSetup : public BackendPinSetup {
public:
  int count = 0;
  bool addReservePin(unsigned int, int, const char*) override {
    count++;
    return true;
  }
  bool addAvailablePin(unsigned int, int) override { return true; }
};

int main() {
  Scan scanner;
  assert(strcmp(scanner.getName(), "I2CScanner") == 0);
  assert(!scanner.runTask());
  assert(scanner.setupTask(nullptr));
  assert(scanner.executeTask());

  // reservePins forwards to i2cWire
  MockPinSetup ps;
  scanner.reservePins(&ps);
  assert(i2cWire.pinsReserved);
  assert(ps.count == 2);

  // addCmd registers "scan"
  TerminalCommand cmd;
  scanner.addCmd(&cmd);
  assert(cmd.cmds.size() == 1);
  assert(cmd.cmds[0].cmd == "scan");

  // Empty bus
  OutputInterface term;
  cmd.cmds[0].fn(&term);
  assert(i2cWire.takeCount == 126);
  assert(i2cWire.giveCount == 126);
  bool foundNone = false;
  for (const auto& l : term.lines) {
    if (l.find("No I2C devices found") != std::string::npos) foundNone = true;
  }
  assert(foundNone);

  // Bus with device at 0x08 (error=4), 0x20 (ACK=0), 0x50 (ACK=0)
  term.lines.clear();
  i2cWire.wire.statusMap[0x08] = 4;
  i2cWire.wire.statusMap[0x20] = 0;
  i2cWire.wire.statusMap[0x50] = 0;
  scanner.scani2c(&term);

  bool sawErr08 = false, saw20 = false, saw50 = false, sawDone = false;
  for (const auto& l : term.lines) {
    if (l.find("0x08") != std::string::npos) sawErr08 = true;
    if (l.find("0x20") != std::string::npos) saw20 = true;
    if (l.find("0x50") != std::string::npos) saw50 = true;
    if (l.find("done") != std::string::npos) sawDone = true;
  }
  assert(sawErr08 && saw20 && saw50 && sawDone);

  printf("scantest passed\n");
  return 0;
}
