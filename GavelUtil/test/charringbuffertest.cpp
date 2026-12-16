#include "../src/charringbuffer.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

unsigned long micros() {
  return 0;
}

static void test_initial_state() {
  unsigned char storage[8];
  CharRingBuffer rb(storage, sizeof(storage));

  assert(rb.capacity() == 8);
  assert(rb.available() == 0);
  assert(rb.space() == 8);
  assert(rb.empty());
  assert(!rb.full());
  assert(rb.peek() == -1);
  assert(rb.pop() == -1);
  assert(rb.read() == -1);
}

static void test_push_pop_peek_and_byte_values() {
  unsigned char storage[4];
  CharRingBuffer rb(storage, sizeof(storage));

  // Verify 0x00 and 0xFF are not confused with -1 (empty)
  assert(rb.push(0x00));
  assert(rb.push(0xFF));
  assert(rb.push('A'));
  assert(rb.available() == 3);
  assert(rb.space() == 1);
  assert(!rb.empty());
  assert(!rb.full());

  assert(rb.peek() == 0x00);
  assert(rb.pop() == 0x00);
  assert(rb.peek() == 0xFF);
  assert(rb.pop() == 0xFF);
  assert(rb.read() == 'A');
  assert(rb.empty());
  assert(rb.pop() == -1);
}

static void test_full_and_wraparound() {
  unsigned char storage[4];
  CharRingBuffer rb(storage, sizeof(storage));

  assert(rb.push('1'));
  assert(rb.push('2'));
  assert(rb.push('3'));
  assert(rb.push('4'));
  assert(rb.full());
  assert(rb.space() == 0);
  assert(!rb.push('5'));
  assert(rb.write(static_cast<uint8_t>('5')) == 0);

  // Pop two and push two more to wrap head_ around
  assert(rb.pop() == '1');
  assert(rb.pop() == '2');
  assert(!rb.full());
  assert(rb.space() == 2);

  assert(rb.push('5'));
  assert(rb.push('6'));
  assert(rb.full());

  assert(rb.pop() == '3');
  assert(rb.pop() == '4');
  assert(rb.pop() == '5');
  assert(rb.pop() == '6');
  assert(rb.empty());
}

static void test_bulk_write_read_and_stream() {
  unsigned char storage[6];
  CharRingBuffer rb(storage, sizeof(storage));

  assert(rb.write(nullptr, 3) == 0);
  assert(rb.write(reinterpret_cast<const unsigned char*>("abc"), 0) == 0);

  const unsigned char msg[] = "HelloWorld";
  int written = rb.write(msg, 10);
  assert(written == 6);
  assert(rb.full());

  unsigned char out[8] = {0};
  assert(rb.read(nullptr, 4) == 0);
  assert(rb.read(out, 0) == 0);
  int rd = rb.read(out, 4);
  assert(rd == 4);
  assert(memcmp(out, "Hell", 4) == 0);
  assert(rb.available() == 2);

  // Polymorphic Stream usage
  Stream* stream = &rb;
  assert(stream->available() == 2);
  assert(stream->peek() == 'o');
  assert(stream->read() == 'o');
  assert(stream->write(static_cast<uint8_t>('!')) == 1);
  const uint8_t extra[] = {'?', '#'};
  assert(stream->write(extra, 2) == 2);

  rd = rb.read(out, 8);
  assert(rd == 4);
  assert(memcmp(out, "W!?#", 4) == 0);
  assert(rb.empty());
}

static void test_clear() {
  unsigned char storage[5];
  CharRingBuffer rb(storage, sizeof(storage));

  rb.write(reinterpret_cast<const unsigned char*>("12345"), 5);
  assert(rb.full());
  rb.clear();
  assert(rb.empty());
  assert(rb.available() == 0);
  assert(rb.space() == 5);
  assert(rb.peek() == -1);
  assert(rb.push('Z'));
  assert(rb.pop() == 'Z');
}

int main() {
  test_initial_state();
  test_push_pop_peek_and_byte_values();
  test_full_and_wraparound();
  test_bulk_write_read_and_stream();
  test_clear();

  printf("charringbuffertest passed\n");
  return 0;
}
