#include "../src/analysis.cpp"

#include "../../GavelUtil/src/lock.cpp"

#include <assert.h>
#include <stdio.h>

static void test_initial_and_validation() {
  Analysis analysis;

  double val = 0.0;
  assert(!analysis.getSamplesPerSecond(&val));
  assert(!analysis.getSamplesPerSecond(nullptr));
  assert(!analysis.getHertz(CHANNEL_1, &val));
  assert(!analysis.getDutyCycle(CHANNEL_1, &val));
  assert(!analysis.getCurrentSample(nullptr));

  assert(!analysis.getPeakAnalog(MAX_CHANNEL, &val));
  assert(!analysis.getAvgAnalog(MAX_CHANNEL, &val));
  assert(!analysis.getPeakAnalog(CHANNEL_1, nullptr));
  assert(!analysis.getAvgAnalog(CHANNEL_1, nullptr));

  ProcessedSample ps;
  assert(analysis.getCurrentSample(&ps));
  assert(ps.timestamp == 0);
  assert(ps.signal[CHANNEL_1] == UNKNOWN);
  assert(ps.signal[CHANNEL_2] == UNKNOWN);
}

static void test_square_wave_analysis() {
  Analysis analysis;
  analysis.setMaxVoltage(4000); // high > 3000, low < 1000

  // Feed 600 cycles of 10,000 us period (100 Hz), 50% duty cycle, 1,000 us per sample (1000 sps)
  unsigned long ts = 1000;
  bool sawRising = false;
  bool sawFalling = false;

  for (int cycle = 0; cycle < 600; ++cycle) {
    for (int step = 0; step < 10; ++step) {
      RawSample raw;
      raw.timestamp = ts;
      raw.raw[CHANNEL_1] = (step < 5) ? 3800 : 200;
      raw.raw[CHANNEL_2] = 2000; // mid-band -> UNKNOWN
      analysis.sampleReceived(&raw);

      ProcessedSample ps;
      assert(analysis.getCurrentSample(&ps));
      if (ps.signal[CHANNEL_1] == RISING_EDGE) sawRising = true;
      if (ps.signal[CHANNEL_1] == FALLING_EDGE) sawFalling = true;
      assert(ps.signal[CHANNEL_2] == UNKNOWN);

      ts += 1000;
    }
  }

  assert(sawRising);
  assert(sawFalling);

  double sps = 0.0;
  assert(analysis.getSamplesPerSecond(&sps));
  assert(sps > 900.0 && sps < 1100.0);

  double peak = 0.0;
  assert(analysis.getPeakAnalog(CHANNEL_1, &peak));
  assert(peak > 0.0 && peak <= 3800.0);

  double avg = 0.0;
  assert(analysis.getAvgAnalog(CHANNEL_1, &avg));
  assert(avg > 0.0);

  double hz = 0.0;
  assert(analysis.getHertz(CHANNEL_1, &hz));
  assert(hz > 0.0);

  double duty = 0.0;
  assert(analysis.getDutyCycle(CHANNEL_1, &duty));
  assert(duty >= 0.0 && duty <= 100.0);
}

int main() {
  test_initial_and_validation();
  test_square_wave_analysis();

  printf("analysistest passed\n");
  return 0;
}
