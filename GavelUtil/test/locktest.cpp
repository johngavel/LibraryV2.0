#include "../src/lock.cpp"

#include <assert.h>
#include <stdio.h>
#include <thread>

static void test_mutex_basic_and_polymorphic() {
  Mutex mtx;
  Lock* lock = &mtx;
  lock->take();
  lock->give();

  int shared = 0;
  auto worker = [&]() {
    for (int i = 0; i < 1000; ++i) {
      mtx.take();
      shared++;
      mtx.give();
    }
  };

  std::thread t1(worker);
  std::thread t2(worker);
  t1.join();
  t2.join();
  assert(shared == 2000);
}

static void test_semlock_basic_and_polymorphic() {
  SemLock sem;
  Lock* lock = &sem;
  lock->take();
  lock->give();

  int shared = 0;
  auto worker = [&]() {
    for (int i = 0; i < 1000; ++i) {
      sem.take();
      shared++;
      sem.give();
    }
  };

  std::thread t1(worker);
  std::thread t2(worker);
  t1.join();
  t2.join();
  assert(shared == 2000);
}

int main() {
  test_mutex_basic_and_polymorphic();
  test_semlock_basic_and_polymorphic();

  printf("locktest passed\n");
  return 0;
}
