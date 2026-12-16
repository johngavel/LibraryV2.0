#ifndef __GAVEL_UTIL_TEST_SEMPHR_H
#define __GAVEL_UTIL_TEST_SEMPHR_H

#include "FreeRTOS.h"

#include <mutex>

struct MockSemaphore {
  std::mutex mtx;
  int takeCount = 0;
  int giveCount = 0;
  bool locked = false;
};

using SemaphoreHandle_t = MockSemaphore*;

inline SemaphoreHandle_t xSemaphoreCreateMutex() {
  return new MockSemaphore();
}

inline BaseType_t xSemaphoreTake(SemaphoreHandle_t xSemaphore, TickType_t /*xBlockTime*/) {
  if (!xSemaphore) return pdFALSE;
  xSemaphore->mtx.lock();
  xSemaphore->locked = true;
  xSemaphore->takeCount++;
  return pdTRUE;
}

inline BaseType_t xSemaphoreGive(SemaphoreHandle_t xSemaphore) {
  if (!xSemaphore) return pdFALSE;
  xSemaphore->giveCount++;
  xSemaphore->locked = false;
  xSemaphore->mtx.unlock();
  return pdTRUE;
}

#endif // __GAVEL_UTIL_TEST_SEMPHR_H
