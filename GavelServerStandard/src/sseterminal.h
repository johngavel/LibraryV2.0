#ifndef __GAVEL_SSE_TERM_H
#define __GAVEL_SSE_TERM_H

#include <GavelFileSystem.h>
#include <GavelTaskManager.h>
#include <GavelUtil.h>

void setupTerminalAPI(ArrayDirectory* dir, TaskManager* taskManager);

class SSECmd : public DynamicFile {
public:
  SSECmd()
      : DynamicFile("terminal_command.json", READ_WRITE, _fileBuffer, sizeof(_fileBuffer) - 1),
        _stream(_buffer, sizeof(_buffer)) {
    memset(_fileBuffer, 0, sizeof(_fileBuffer));
  };
  virtual bool createReadData() override { return true; };

  virtual bool parseWriteData() override {
    _fileBuffer[sizeof(_fileBuffer) - 1] = '\0';
    size_t len = strnlen(_fileBuffer, sizeof(_fileBuffer) - 1);
    if (len == 0) return false;

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, _fileBuffer, len);

    if (error) return false;

    if (!doc["command"].is<const char*>()) return false;
    const char* cmd = doc["command"].as<const char*>();
    if (cmd == nullptr) return false;

    _stream.println(cmd);

    return true;
  };

  Stream* stream() { return &_stream; };

private:
  char _fileBuffer[200];
  unsigned char _buffer[200];
  CharRingBuffer _stream;
};

class SSEEvent : public StreamFile {
public:
  SSEEvent() : StreamFile("terminal_events.stream", READ_ONLY, sizeof(_buffer)), _stream(_buffer, sizeof(_buffer)) {};
  virtual bool createReadData() override {
    char charBuffer[256];
    unsigned int lengthBuffer = 0;
    memset(charBuffer, 0, sizeof(charBuffer));
    while (_stream.available()) {
      int byteVal = _stream.pop();
      if (byteVal < 0) break;
      unsigned char c = (unsigned char) byteVal;
      if (c == '\r') continue;
      if (c == '\n') {
        sseBroadcastDataLines(charBuffer, lengthBuffer);
        endSseEvent(); // close the event here
        lengthBuffer = 0;
      } else {
        if (lengthBuffer == sizeof(charBuffer)) {
          // Buffer full mid-line: emit more data lines but DO NOT end event
          sseBroadcastDataLines(charBuffer, lengthBuffer);
          lengthBuffer = 0;
        }
        charBuffer[lengthBuffer++] = static_cast<char>(c);
      }
    }
    // Final flush only if there is pending data
    if (lengthBuffer > 0) {
      sseBroadcastDataLines(charBuffer, lengthBuffer);
      endSseEvent();
    }
    return true;
  };

  virtual bool parseWriteData() override { return true; };

  Stream* stream() { return &_stream; };

  void sseBroadcastDataLines(const char* payload, unsigned int length) {
    if (length > 0 && !payload) return;
    size_t expected = 6 + (size_t) length + 1;
    if (ringBuffer.space() < expected) {
      _overflow = true;
      ++_droppedEvents;
      return;
    }
    size_t w = 0;
    // Write "data: " + payload chunk + "\n" WITHOUT closing the event
    w += write((const uint8_t*) "data: ", 6);     // "data: "
    w += write((const uint8_t*) payload, length); // payload bytes
    w += write((const uint8_t*) "\n", 1);         // end of data line
    if (w != expected) {
      _overflow = true;
      ++_droppedEvents;
    }
  };

  // Call this once when the logical message (line) is complete
  inline void endSseEvent() {
    if (write((const uint8_t*) "\n", 1) != 1) {
      _overflow = true;
      ++_droppedEvents;
    }
  }

  void sseBroadcastEvent(const char* eventName, const char* payload) {
    if (!eventName || !payload) return;
    size_t eventLen = strlen(eventName);
    size_t payloadLen = strlen(payload);
    size_t expected = 7 + eventLen + 1 + 6 + payloadLen + 1 + 1;
    if (ringBuffer.space() < expected) {
      _overflow = true;
      ++_droppedEvents;
      return;
    }
    size_t w = 0;
    // Emits a named event with one data line
    w += write((const uint8_t*) "event: ", 7); // "event: "
    w += write((const uint8_t*) eventName, eventLen);
    w += write((const uint8_t*) "\n", 1); // end of data line
    w += write((const uint8_t*) "data: ", 6);
    w += write((const uint8_t*) payload, payloadLen);
    w += write((const uint8_t*) "\n", 1); // end of data line
    w += write((const uint8_t*) "\n", 1); // blank line to end event
    if (w != expected) {
      _overflow = true;
      ++_droppedEvents;
    }
  }

  bool hasOverflow() const { return _overflow; }
  unsigned long droppedEvents() const { return _droppedEvents; }
  void clearOverflow() {
    _overflow = false;
    _droppedEvents = 0;
  }

private:
  unsigned char _buffer[16384];
  CharRingBuffer _stream;
  bool _overflow = false;
  unsigned long _droppedEvents = 0;
};

class SSETerminal : public Task {
public:
  SSETerminal() : Task("SSETerminal"), terminal(command.stream(), event.stream()) {};
  void configure(const char* __promptString, void (*function)(OutputInterface*)) {
    memset(promptString, 0, sizeof(promptString));
    if (__promptString) {
      strncpy(promptString, __promptString, sizeof(promptString) - 1);
      promptString[sizeof(promptString) - 1] = '\0';
    }
    bannerFunction = function;
  };
  virtual void addCmd(TerminalCommand* __termCmd) override {
    if (__termCmd) {
      __termCmd->addCmd("connect", "", "Prints welcome message for connecting clients",
                        [this](TerminalLibrary::OutputInterface* terminal) { connectedCmd(terminal); });
    }
  };
  virtual void reservePins(BackendPinSetup* pinsetup) override {};
  virtual bool setupTask(OutputInterface* __terminal) override {
    setRefreshMilli(10);
    terminal.setup();
    terminal.setEcho(false);
    terminal.setColor(true);
    if (bannerFunction) terminal.setBannerFunction(bannerFunction);
    terminal.setPromptString(promptString);
    terminal.setTerminalName("SSE Terminal");
    heartbeat.setRefreshSeconds(5);
    return true;
  };
  virtual bool executeTask() override {
    terminal.loop();
    if (event.isOpen()) {
      if (heartbeat.expired()) event.sseBroadcastEvent("heartbeat", "ping");
      event.createReadData();
    }
    return true;
  };
  SSEEvent event;
  SSECmd command;
  Terminal terminal;

private:
  Timer heartbeat;
  void (*bannerFunction)(OutputInterface*) = nullptr;
  char promptString[20] = {0};
  void connectedCmd(OutputInterface* terminal) {
    terminal->setContext(0, nullptr);
    terminal->banner();
    terminal->prompt();
  }
};

#endif // __GAVEL_SSE_TERM_H
