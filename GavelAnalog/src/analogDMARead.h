#ifndef __GAVEL_ANALOG_DMA_READ_H
#define __GAVEL_ANALOG_DMA_READ_H

#include <GavelTask.h>
#include <GavelUtil.h>

// Capture Pin 0 is GPIO26
// Capture Pin 1 is GPIO27
// Capture Pin 2 is GPIO28
#define CAPTURE_PINS 2
#define DMA_BUFFERS 2
#define ROUND_ROBIN_MASK 0x03
#define CAPTURE_DEPTH 5000
#define CAPTURE_BUFFER_SIZE (CAPTURE_DEPTH * sizeof(uint16_t))
static_assert(DMA_BUFFERS == 2, "Ping-pong DMA requires 2 buffers");

typedef struct {
  unsigned long timestamp;
  unsigned long sampleTime_us;
  uint16_t capture_buf[CAPTURE_DEPTH];
} ADC_BUFFER;

class TransferCapture {
public:
  virtual void processCapture(ADC_BUFFER* buffer) = 0;
};

class AnalogDmaRead : public Task {
public:
  AnalogDmaRead() : Task("AnalogDmaRead") { memset(buffer, 0, sizeof(buffer)); };
  void setTransfer(TransferCapture* __transfer) { transfer = __transfer; };
  virtual void addCmd(TerminalCommand* __termCmd) override {};
  virtual void reservePins(BackendPinSetup* pinsetup) override {};
  virtual bool setupTask(OutputInterface* __terminal) override;
  bool executeTask();
  ADC_BUFFER* getData();
  AvgStopWatch analysisTime;
  AvgStopWatch totalTime;
  AvgStopWatch downTime;

private:
  void setupDMA();
  void gatherSamples();
  void startSample();
  void analyseBuffer();
  void finishSample();
  ADC_BUFFER buffer[DMA_BUFFERS];
  int currentBuffer = 0;
  int lastBuffer = 0;
  bool hasPreviousCapture = false;
  dma_channel_config cfg;
  uint dma_chan;
  TransferCapture* transfer = nullptr;
};

#endif // __GAVEL_ANALOG_DMA_READ_H