#include "../src/average.h"

#include <assert.h>
#include <stdio.h>

int main() {
  // Default window (1000) with 12-bit ADC values
  {
    Average avg;
    for (int i = 0; i < 6000; ++i) { avg.sample(4095); }
    unsigned long got = avg.getAverage();
    assert(got >= 4090 && got <= 4095);
    avg.reset();
    assert(avg.getAverage() == 0);
  }

  // Large microsecond values must not overflow 32-bit math
  {
    Average avg(1000);
    for (int i = 0; i < 6000; ++i) { avg.sample(1000000UL); }
    unsigned long got = avg.getAverage();
    assert(got >= 999000UL && got <= 1000000UL);
  }

  // Very large stopwatch values (~1 hour in us)
  {
    Average avg(20);
    for (int i = 0; i < 300; ++i) { avg.sample(3600000000UL); }
    unsigned long got = avg.getAverage();
    assert(got >= 3599000000UL && got <= 3600000000UL);
  }

  // High-frequency window (100000) must advance instead of truncating alpha to 0
  {
    Average avg(100000);
    for (int i = 0; i < 500000; ++i) { avg.sample(100); }
    unsigned long got = avg.getAverage();
    assert(got >= 99 && got <= 100);

    // Must also track transitions downward after settling
    for (int i = 0; i < 200000; ++i) { avg.sample(50); }
    assert(avg.getAverage() < got);
  }

  // Window size 0 behaves like window size 1 (immediate tracking)
  {
    Average avg(0);
    avg.sample(12345);
    assert(avg.getAverage() == 12345);
    avg.sample(678);
    assert(avg.getAverage() == 678);
  }

  // Dynamic setWindowSize and ULONG_MAX saturation
  {
    Average avg(10);
    avg.sample(100);
    unsigned long first = avg.getAverage();
    assert(first > 0 && first < 100);

    avg.setWindowSize(1);
    avg.sample(ULONG_MAX);
    assert(avg.getAverage() == ULONG_MAX);
  }

  printf("averagetest passed\n");
  return 0;
}
