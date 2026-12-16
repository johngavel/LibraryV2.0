#include "../src/taskclass.cpp"

#include "../../GavelUtil/src/lock.cpp"
#include "../../GavelUtil/src/timer.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static unsigned long g_micros = 0;
unsigned long micros() {
  return g_micros;
}

class MockTask : public Task {
public:
  MockTask(const char* name, bool setupRet = true, bool execRet = true)
      : Task(name), setupRet_(setupRet), execRet_(execRet) {}
  MockTask(const char* name, IdGenerator& gen) : Task(name, gen), setupRet_(true), execRet_(true) {}

  void addCmd(TerminalCommand* /*__termCmd*/) override {}
  void reservePins(BackendPinSetup* /*pinsetup*/) override {}
  bool setupTask(OutputInterface* __terminal) override {
    setupCalls++;
    lastTerminal = __terminal;
    return setupRet_;
  }
  bool executeTask() override {
    execCalls++;
    g_micros += 250; // simulate 250 us of work
    return execRet_;
  }

  int setupCalls = 0;
  int execCalls = 0;
  OutputInterface* lastTerminal = nullptr;

private:
  bool setupRet_;
  bool execRet_;
};

int main() {
  g_micros = 1000;
  OutputInterface term;

  // Default constructor uses taskID()
  MockTask t1("BlinkTask", true, true);
  assert(t1.getId() >= TASK_ID);
  assert(strcmp(t1.getName(), "BlinkTask") == 0);
  assert(t1.getCore() == 0);
  assert(t1.runTask());

  // Custom IdGenerator
  IdGenerator customGen(9000);
  MockTask t2("CustomTask", customGen);
  assert(t2.getId() == 9000);

  // Core bounds checking
  t1.setCore(1);
  assert(t1.getCore() == 1);
  t1.setCore(-1);
  assert(t1.getCore() == 0);
  t1.setCore(CPU_CORES);
  assert(t1.getCore() == 0);

  // setup() is idempotent and caches setupStatus
  assert(t1.setup(&term) == true);
  assert(t1.setupCalls == 1);
  assert(t1.lastTerminal == &term);
  assert(t1.setup(nullptr) == true);
  assert(t1.setupCalls == 1);

  MockTask failTask("FailTask", false, false);
  assert(failTask.setup(&term) == false);
  assert(failTask.setup(&term) == false);
  assert(failTask.setupCalls == 1);

  // Timer + loop() execution
  t1.setRefreshMilli(10); // 10,000 us
  assert(t1.getRefreshRate() == 10000);
  t1.reset(g_micros);

  // Not yet expired
  g_micros += 5000;
  assert(t1.loop() == false);
  assert(t1.execCalls == 0);

  // Expired -> executeTask runs and execution stopwatch records ~250 us
  g_micros += 5000;
  assert(t1.loop() == true);
  assert(t1.execCalls == 1);
  assert(t1.getExecutionTime()->highWaterMark() == 250);

  // runTask(bool)
  assert(t1.runTask(false) == false);
  assert(t1.runTask() == false);
  assert(t1.runTask(true) == true);

  // Timer stopped halts executeTask()
  t1.runTimer(false);
  g_micros += 50000;
  assert(t1.loop() == false);
  assert(t1.execCalls == 1);

  printf("taskclasstest passed\n");
  return 0;
}
