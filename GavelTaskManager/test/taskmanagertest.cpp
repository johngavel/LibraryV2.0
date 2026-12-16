#include "../src/taskmanager.cpp"

#include "../../GavelTask/src/taskclass.cpp"
#include "../../GavelUtil/src/datastructure.cpp"
#include "../../GavelUtil/src/lock.cpp"
#include "../../GavelUtil/src/stringbuilder.cpp"
#include "../../GavelUtil/src/stringutils.cpp"
#include "../../GavelUtil/src/timer.cpp"
#include "../src/idle.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned long g_micros = 0;
unsigned long micros() {
  return g_micros;
}

class MockPinSetup : public BackendPinSetup {
public:
  int reservedCount = 0;
  bool addReservePin(unsigned int, int, const char*) override {
    reservedCount++;
    return true;
  }
  bool addAvailablePin(unsigned int, int) override { return true; }
};

class MockTask : public Task {
public:
  MockTask(const char* name, bool execRet = true) : Task(name), execRet_(execRet) {}
  void addCmd(TerminalCommand*) override { cmdAdded++; }
  void reservePins(BackendPinSetup* ps) override {
    if (ps) ps->addReservePin(0, 1, "mock");
  }
  bool setupTask(OutputInterface*) override {
    setRefreshMilli(5);
    return true;
  }
  bool executeTask() override {
    execCount++;
    return execRet_;
  }
  int cmdAdded = 0;
  int execCount = 0;

private:
  bool execRet_;
};

int main() {
  g_micros = 1000;
  g_mock_term_cmd.cmds.clear();

  // IdleTask delay clamping
  IdleTask idle;
  idle.setupTask(nullptr);
  idle.setDelay(1); // <= MIN_IDLE_TIME -> 0
  idle.loop();
  assert(g_last_delay_ms == 0);

  idle.setDelay(15);
  idle.loop();
  assert(g_last_delay_ms == 15);

  idle.setDelay(500); // > MAX_IDLE_TIME -> 100
  idle.loop();
  assert(g_last_delay_ms == MAX_IDLE_TIME);

  // TaskManager add / getTask / reservePins
  TaskManager mgr;
  assert(!mgr.add(nullptr));
  assert(mgr.getTaskCount() == 0);
  assert(mgr.getTask(0) == nullptr);

  MockTask t0("Core0Task", true);
  MockTask t1("Core1Task", true);
  t1.setCore(1);
  assert(mgr.add(&t0));
  assert(mgr.add(&t1));
  assert(mgr.getTaskCount() == 2);
  assert(mgr.getTask(0) == &t0);
  assert(mgr.getTask(1) == &t1);
  assert(mgr.getTask(2) == nullptr);

  MockPinSetup pinSetup;
  mgr.reservePins(&pinSetup);
  assert(pinSetup.reservedCount == 2);

  // setupTask enqueues TaskManager itself + 2 IdleTasks
  OutputInterface term;
  assert(mgr.setupTask(&term));
  assert(mgr.getTaskCount() == 5);
  assert(t0.cmdAdded == 1 && t1.cmdAdded == 1);
  assert(!g_mock_term_cmd.cmds.empty());
  assert(g_mock_term_cmd.cmds[0].cmd == "system");

  // loop() on core 0 runs t0 when expired, does not run t1 (core 1)
  rp2040.core = 0;
  g_micros += 10000; // 10ms > 5ms refresh
  mgr.loop();
  assert(t0.execCount == 1);
  assert(t1.execCount == 0);

  // loop() on core 1 runs t1
  rp2040.core = 1;
  mgr.loop();
  assert(t1.execCount == 1);

  // system() command (normal & -v)
  mgr.system(nullptr);
  term.lines.clear();
  mgr.system(&term);
  assert(!term.lines.empty());

  term.lines.clear();
  term.nextParam = "-v";
  term.hasParam = true;
  mgr.system(&term);
  // Verbose mode includes IDLE tasks
  bool foundIdle = false;
  for (const auto& l : term.lines) {
    if (l.find("IDLE") != std::string::npos) foundIdle = true;
  }
  assert(foundIdle);

  printf("taskmanagertest passed\n");
  return 0;
}
