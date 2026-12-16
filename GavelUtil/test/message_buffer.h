#ifndef __GAVEL_UTIL_TEST_MESSAGE_BUFFER_H
#define __GAVEL_UTIL_TEST_MESSAGE_BUFFER_H

#include "FreeRTOS.h"

#include <algorithm>
#include <cstring>
#include <deque>
#include <vector>

struct StaticMessageBuffer_t {
  uint8_t* storage = nullptr;
  size_t totalBytes = 0;
  size_t usedBytes = 0;
  std::deque<std::vector<uint8_t>> messages;
};

using MessageBufferHandle_t = StaticMessageBuffer_t*;

inline MessageBufferHandle_t xMessageBufferCreateStatic(size_t xBufferSizeBytes, uint8_t* pucMessageBufferStorageArea,
                                                        StaticMessageBuffer_t* pxStaticMessageBuffer) {
  if (!pxStaticMessageBuffer || !pucMessageBufferStorageArea || xBufferSizeBytes == 0) return nullptr;
  pxStaticMessageBuffer->storage = pucMessageBufferStorageArea;
  pxStaticMessageBuffer->totalBytes = xBufferSizeBytes;
  pxStaticMessageBuffer->usedBytes = 0;
  pxStaticMessageBuffer->messages.clear();
  return pxStaticMessageBuffer;
}

inline BaseType_t xMessageBufferIsFull(MessageBufferHandle_t xMessageBuffer) {
  if (!xMessageBuffer) return pdTRUE;
  // In MessageBuffer::count(), each message consumes (size + 4) bytes
  // If we don't know the next message size, check if any space > 4 remains
  return (xMessageBuffer->usedBytes >= xMessageBuffer->totalBytes) ? pdTRUE : pdFALSE;
}

inline BaseType_t xMessageBufferIsEmpty(MessageBufferHandle_t xMessageBuffer) {
  if (!xMessageBuffer) return pdTRUE;
  return xMessageBuffer->messages.empty() ? pdTRUE : pdFALSE;
}

inline size_t xMessageBufferSpacesAvailable(MessageBufferHandle_t xMessageBuffer) {
  if (!xMessageBuffer || xMessageBuffer->usedBytes >= xMessageBuffer->totalBytes) return 0;
  return xMessageBuffer->totalBytes - xMessageBuffer->usedBytes;
}

inline size_t xMessageBufferSend(MessageBufferHandle_t xMessageBuffer, const void* pvTxData, size_t xDataLengthBytes,
                                 TickType_t /*xTicksToWait*/) {
  if (!xMessageBuffer || !pvTxData || xDataLengthBytes == 0) return 0;
  size_t needed = xDataLengthBytes + 4;
  if (xMessageBufferSpacesAvailable(xMessageBuffer) < needed) return 0;
  std::vector<uint8_t> msg(xDataLengthBytes);
  std::memcpy(msg.data(), pvTxData, xDataLengthBytes);
  xMessageBuffer->messages.push_back(std::move(msg));
  xMessageBuffer->usedBytes += needed;
  return xDataLengthBytes;
}

inline size_t xMessageBufferReceive(MessageBufferHandle_t xMessageBuffer, void* pvRxData, size_t xBufferLengthBytes,
                                    TickType_t /*xTicksToWait*/) {
  if (!xMessageBuffer || !pvRxData || xMessageBuffer->messages.empty()) return 0;
  const auto& front = xMessageBuffer->messages.front();
  if (front.size() > xBufferLengthBytes) return 0;
  size_t len = front.size();
  std::memcpy(pvRxData, front.data(), len);
  xMessageBuffer->usedBytes -= (len + 4);
  xMessageBuffer->messages.pop_front();
  return len;
}

#endif // __GAVEL_UTIL_TEST_MESSAGE_BUFFER_H
