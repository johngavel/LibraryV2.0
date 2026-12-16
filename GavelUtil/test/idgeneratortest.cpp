#include "../src/idgenerator.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <utility>

static void test_id_generator_sequence_and_check() {
  IdGenerator gen(3000);
  assert(gen.generateId() == 3000);
  assert(gen.generateId() == 3001);
  assert(gen.generateId() == 3002);

  assert(gen.checkId(3000));
  assert(gen.checkId(3500));
  assert(gen.checkId(3999));
  assert(!gen.checkId(2999));
  assert(!gen.checkId(4000));
}

static void test_global_generators() {
  unsigned short m1 = memoryID().generateId();
  unsigned short m2 = memoryID().generateId();
  assert(m1 == MEMORY_ID);
  assert(m2 == MEMORY_ID + 1);
  assert(memoryID().checkId(m1));

  unsigned short h1 = hardwareID().generateId();
  assert(h1 == HARDWARE_ID);
  assert(hardwareID().checkId(h1));

  unsigned short i1 = idleID().generateId();
  assert(i1 == IDLE_ID);
  assert(idleID().checkId(i1));

  unsigned short s1 = systemID().generateId();
  assert(s1 == SYSTEM_ID);
  assert(systemID().checkId(s1));

  unsigned short t1 = taskID().generateId();
  assert(t1 == TASK_ID);
  assert(taskID().checkId(t1));

  unsigned short x1 = miscID().generateId();
  assert(x1 == MISC_ID);
  assert(miscID().checkId(x1));
}

static void test_identifiable() {
  IdGenerator localGen(7000);
  Identifiable a(localGen, "SensorA");
  Identifiable b(localGen, "VeryLongDeviceNameExceedingTwentyChars");

  assert(a.getId() == 7000);
  assert(b.getId() == 7001);
  assert(strcmp(a.getName(), "SensorA") == 0);

  // Truncated to NAME_LENGTH - 1 (19 chars) and NUL-terminated
  assert(strlen(b.getName()) == NAME_LENGTH - 1);
  assert(strncmp(b.getName(), "VeryLongDeviceNameE", NAME_LENGTH - 1) == 0);

  a.overrideID(7777);
  assert(a.getId() == 7777);

  a.setName("Short");
  assert(strcmp(a.getName(), "Short") == 0);

  // Move construction
  Identifiable moved(std::move(a));
  assert(moved.getId() == 7777);
  assert(strcmp(moved.getName(), "Short") == 0);
}

int main() {
  test_id_generator_sequence_and_check();
  test_global_generators();
  test_identifiable();

  printf("idgeneratortest passed\n");
  return 0;
}
