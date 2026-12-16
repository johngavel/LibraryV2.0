#include "../src/communication.cpp"

#include "../src/datastructure.cpp"
#include "../src/lock.cpp"

#include <assert.h>
#include <stdio.h>

// MessageBuffer declares get() in communication.h without definitions in communication.cpp.
bool MessageBuffer::get(unsigned long /*index*/, void* /*element*/) {
  return false;
}
void* MessageBuffer::get(unsigned long /*index*/) {
  return nullptr;
}

template <typename QueueT> static void test_classic_sync_queue(const char* name) {
  QueueT q(3, sizeof(int));
  assert(q.empty());
  assert(!q.full());
  assert(!q.error());
  assert(q.count() == 0);
  assert(q.highWaterMark() == 0);

  int v1 = 10, v2 = 20, v3 = 30, v4 = 40;
  assert(q.push(&v1));
  assert(q.push(&v2));
  assert(q.push(&v3));
  assert(q.full());
  assert(!q.empty());
  assert(q.count() == 3);
  assert(q.highWaterMark() == 3);

  // Push when full fails
  assert(!q.push(&v4));

  // Indexed get (copy and pointer)
  int out = 0;
  assert(q.get(0, &out) && out == 10);
  assert(q.get(1, &out) && out == 20);
  assert(q.get(2, &out) && out == 30);
  assert(!q.get(3, &out));
  int* ptr = static_cast<int*>(q.get(1));
  assert(ptr != nullptr && *ptr == 20);
  assert(q.get(3) == nullptr);

  // Pop FIFO
  assert(q.pop(&out) && out == 10);
  assert(q.pop(&out) && out == 20);
  assert(q.count() == 1);
  // highWaterMark() resets to 0 after being read
  assert(q.highWaterMark() == 0);

  // Clear and reuse
  q.clear();
  assert(q.empty());
  assert(q.count() == 0);
  assert(!q.pop(&out));
  assert(q.push(&v4));
  assert(q.pop(&out) && out == 40);

  printf("  %s passed\n", name);
}

static void test_message_buffer() {
  // Each message in FreeRTOS MessageBuffer uses (sizeOfElement + 4) bytes.
  // MessageBuffer allocates capacity * sizeOfElement bytes total.
  // With capacity=6, sizeOfElement=8 -> 48 bytes total -> fits 4 messages of 12 bytes each.
  MessageBuffer mb(6, sizeof(int));
  assert(mb.empty());
  assert(!mb.full());
  assert(!mb.error());
  assert(mb.count() == 0);
  assert(mb.highWaterMark() == 0);

  // Popping from empty sets error
  int out = 0;
  assert(!mb.pop(&out));
  assert(mb.error());

  // Null element sets error
  assert(!mb.push(nullptr));
  assert(mb.error());

  int a = 11, b = 22, c = 33;
  assert(mb.push(&a));
  assert(!mb.error());
  assert(!mb.empty());
  assert(mb.count() == 1);

  assert(mb.push(&b));
  assert(mb.push(&c));
  assert(mb.count() == 3);

  assert(mb.pop(&out) && out == 11);
  assert(mb.pop(&out) && out == 22);
  assert(mb.pop(&out) && out == 33);
  assert(mb.empty());
  assert(mb.count() == 0);

  // Caller-provided static storage
  unsigned char storage[32];
  MessageBuffer mbStatic(4, sizeof(int), storage);
  assert(mbStatic.empty());
  int x = 99;
  assert(mbStatic.push(&x));
  assert(mbStatic.pop(&out) && out == 99);

  printf("  MessageBuffer passed\n");
}

int main() {
  test_classic_sync_queue<MutexQueue>("MutexQueue");
  test_classic_sync_queue<SemQueue>("SemQueue");
  test_message_buffer();

  printf("communicationtest passed\n");
  return 0;
}
