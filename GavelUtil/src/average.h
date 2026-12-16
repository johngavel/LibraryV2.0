#ifndef __GAVEL_AVG_H
#define __GAVEL_AVG_H

#include <limits.h>

class Average {
public:
  explicit Average(unsigned long windowSize = 1000) : avg(0.0) { setWindowSize(windowSize); }

  // Floating-point exponential moving average update
  inline void sample(unsigned long value) {
    // avg = alpha * value + (1 - alpha) * avg
    avg += alpha * ((double) value - avg);
  }

  inline unsigned long getAverage() const {
    if (avg <= 0.0) return 0;
    double rounded = avg + 0.5;
    if (rounded >= (double) ULONG_MAX) return ULONG_MAX;
    return (unsigned long) rounded;
  }

  inline void setWindowSize(unsigned long windowSize) {
    if (windowSize == 0) windowSize = 1;
    // alpha = 2 / (windowSize + 1)
    alpha = 2.0 / ((double) windowSize + 1.0);
  }

  inline void reset() { avg = 0.0; }

private:
  double avg;
  double alpha;
};

#endif // __GAVEL_AVG_H