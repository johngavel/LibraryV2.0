#include "../src/stopwatch.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>

static unsigned long g_mock_micros = 0;
unsigned long micros() {
  return g_mock_micros;
}

static void test_stopwatch_basic_and_wrap() {
  StopWatch sw;
  assert(sw.time() == 0);

  sw.start(1000);
  sw.stop(2500);
  assert(sw.time() == 1500);

  // Default micros() arguments
  g_mock_micros = 10000;
  sw.start();
  g_mock_micros = 10750;
  sw.stop();
  assert(sw.time() == 750);

  // 32-bit / unsigned long wrap-around
  unsigned long nearMax = ULONG_MAX - 100;
  sw.start(nearMax);
  sw.stop(49); // elapsed = 150
  assert(sw.time() == 150);

  // Exceeding ONE_HOUR_MS (3600000000) clamps to 0
  sw.start(0);
  sw.stop(ONE_HOUR_MS + 1UL);
  assert(sw.time() == 0);
}

static void test_avg_stopwatch() {
  AvgStopWatch asw(1); // window=1 -> alpha=1.0 (immediate tracking)

  // Calling watermarks before any stop()
  assert(asw.lowWaterMark() == 0);
  assert(asw.highWaterMark() == 0);

  g_mock_micros = 1000;
  asw.start();
  g_mock_micros = 1200;
  asw.stop();
  assert(asw.time() == 200);

  g_mock_micros = 2000;
  asw.start();
  g_mock_micros = 2500;
  asw.stop();
  assert(asw.time() == 500);

  g_mock_micros = 3000;
  asw.start();
  g_mock_micros = 3100;
  asw.stop();
  assert(asw.time() == 100);

  assert(asw.lowWaterMark() == 100);
  assert(asw.highWaterMark() == 500);

  // Reading watermarks resets them
  assert(asw.lowWaterMark() == 0);
  assert(asw.highWaterMark() == 0);
}

int main() {
  test_stopwatch_basic_and_wrap();
  test_avg_stopwatch();

  printf("stopwatchtest passed\n");
  return 0;
}
