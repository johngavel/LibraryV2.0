#ifndef __GAVEL_UTIL_TEST_PICO_SEM_H
#define __GAVEL_UTIL_TEST_PICO_SEM_H

#include <condition_variable>
#include <cstdint>
#include <mutex>

struct semaphore_t {
  std::mutex mtx;
  std::condition_variable cv;
  int16_t permits = 0;
  int16_t max_permits = 1;
  int acquireCount = 0;
  int releaseCount = 0;
};

inline void sem_init(semaphore_t* sem, int16_t initial_permits, int16_t max_permits) {
  std::lock_guard<std::mutex> lock(sem->mtx);
  sem->permits = initial_permits;
  sem->max_permits = max_permits;
  sem->acquireCount = 0;
  sem->releaseCount = 0;
}

inline void sem_acquire_blocking(semaphore_t* sem) {
  std::unique_lock<std::mutex> lock(sem->mtx);
  sem->cv.wait(lock, [sem]() { return sem->permits > 0; });
  sem->permits--;
  sem->acquireCount++;
}

inline bool sem_release(semaphore_t* sem) {
  std::lock_guard<std::mutex> lock(sem->mtx);
  if (sem->permits >= sem->max_permits) return false;
  sem->permits++;
  sem->releaseCount++;
  sem->cv.notify_one();
  return true;
}

#endif // __GAVEL_UTIL_TEST_PICO_SEM_H
