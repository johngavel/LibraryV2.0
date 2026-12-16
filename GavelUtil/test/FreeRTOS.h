#ifndef __GAVEL_UTIL_TEST_FREERTOS_H
#define __GAVEL_UTIL_TEST_FREERTOS_H

#include <cstdint>

using BaseType_t = long;
using UBaseType_t = unsigned long;
using TickType_t = uint32_t;

#define pdFALSE ((BaseType_t) 0)
#define pdTRUE ((BaseType_t) 1)
#define portMAX_DELAY ((TickType_t) 0xFFFFFFFFUL)

#endif // __GAVEL_UTIL_TEST_FREERTOS_H
