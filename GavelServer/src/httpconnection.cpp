#include "httpconnection.h"

#include "contenttype.h"
#include "serverdebug.h"

/*
typedef enum {
  Start,
  ReadingRequestLine,
  ReadingHeaders,
  ReadingBody,
  Complete,
  KeepAlive,
  StreamMode,
  Unknown
} ClientState;
 */
void HttpConnection::execute() {
#ifdef DEBUG_SERVER
  int loopCounter = 0;
#endif
  if ((_client == nullptr) || (!clientConnected(_client))) {
    state = CompleteClientConnection;
    return;
  }
  ClientState oldState = UnknownClientState;
  while (oldState != state) {
#ifdef DEBUG_SERVER
    loopCounter++;
    if (loopCounter > 1) DBG_PRINTF("State Machine: %d --> %d\r\n", oldState, state);
#endif
    oldState = state;
    switch (state) {
    case StartClientConnection:
      if (clientAvailable(_client)) {
        _requestStartMs = millis();
        if (_dfs == nullptr) {
          while (clientAvailable(_client)) clientRead(_client);
          code = ServerErrorReturnCode;
          state = SendHeader;
        } else {
          state = ReadingRequestLine;
        }
      }
      break;
    case ReadingRequestLine:
      if ((millis() - _requestStartMs) > REQUEST_TIMEOUT_MS) {
        clearStateMachine();
        close();
        state = CompleteClientConnection;
        break;
      }
      state = readRequestLine();
      break;
    case ReadingHeaders:
      if ((millis() - _requestStartMs) > REQUEST_TIMEOUT_MS) {
        clearStateMachine();
        close();
        state = CompleteClientConnection;
        break;
      }
      state = readHeaders();
      break;
    case ReadingBody:
      if ((millis() - _requestStartMs) > REQUEST_TIMEOUT_MS) {
        clearStateMachine();
        close();
        state = CompleteClientConnection;
        break;
      }
      state = readBody();
      break;
    case SendHeader: state = sendHeader(); break;
    case CompleteClientConnection: break;
    case KeepAlive: state = processClient(); break;
    case StreamMode: state = processStream(); break;
    case UnknownClientState:
    default: state = StartClientConnection; break;
    }
  }
#ifdef DEBUG_SERVER
  if (loopCounter > 1) DBG_PRINTF("Loop Counter: %d \r\n", loopCounter);
#endif
}

static inline bool isReadMethod(HttpMethod method) {
  switch (method) {
  case HTTP_GET:
  case HTTP_HEAD: return true;
  default: break;
  }
  return false;
}

ClientState HttpConnection::readRequestLine() {
  unsigned int passBytes = 0;
  while (clientAvailable(_client) && passBytes < MAX_BYTES_PER_PASS) {
    int ch = clientRead(_client);
    if (ch < 0) break;
    char c = (char) ch;
    ++passBytes;
    if (_lastWasCr) {
      _lastWasCr = false;
      if (c != '\n') {
        _bufferLen = 0;
        _buffer[0] = '\0';
        closeConnection = true;
        stream = false;
        file = nullptr;
        api = nullptr;
        code = BadRequestReturnCode;
        return SendHeader;
      }
    } else if (c == '\r') {
      _lastWasCr = true;
      continue;
    }
    if (c == '\n') {
      _buffer[_bufferLen] = '\0';
      String line(_buffer);
      line.trim();
      _bufferLen = 0;
      _buffer[0] = '\0';
      if (line.isEmpty()) return StartClientConnection;
#ifdef DEBUG_SERVER
      DBG_PRINTLNS(line);
#endif
      String methodStr, pathStr;
      int firstSpace = line.indexOf(' ');
      int secondSpace = line.indexOf(' ', firstSpace + 1);
      if (firstSpace > 0 && secondSpace > firstSpace) {
        methodStr = line.substring(0, firstSpace);
        pathStr = line.substring(firstSpace + 1, secondSpace);
      }
      method = StringToHttpMethod(methodStr.c_str());
      if (method == HTTP_UNKNOWN) {
        code = NotAllowedReturnCode;
        return SendHeader;
      }

      String fileLocation = normalizePath(pathStr);
      fileLocation = String(SERVER_DIRECTORY) + fileLocation;
      if (!_dfs->verifyFile(fileLocation.c_str())) {
        code = NotFoundReturnCode;
        fileLocation = String(SERVER_DIRECTORY) + "/" + _errorPage;
        bool defaultError = _errorPage.isEmpty() || !_dfs->verifyFile(fileLocation.c_str());
        if (defaultError) { return SendHeader; }
      }
      if (isReadMethod(method))
        file = _dfs->readFile(fileLocation.c_str());
      else
        file = _dfs->writeFile(fileLocation.c_str());
      if (file == nullptr) {
        code = BadRequestReturnCode;
        return SendHeader;
      }
      if (!file) {
        code = ServerErrorReturnCode;
        return SendHeader;
      }
      if (file->isAPI()) {
        api = (APIFile*) file;
        api->getAPI()->method_.set(methodStr.c_str());
        api->getAPI()->query_.processQueryString(normalizeQuery(pathStr).c_str());
      }
      _headerBytes = 0;
      return ReadingHeaders;
    }
    if (_bufferLen >= MAX_HTTP_LINE_LEN) {
      _bufferLen = 0;
      _buffer[0] = '\0';
      closeConnection = true;
      stream = false;
      file = nullptr;
      api = nullptr;
      code = UriTooLongReturnCode;
      return SendHeader;
    }
    _buffer[_bufferLen++] = c;
    _buffer[_bufferLen] = '\0';
  }
  return ReadingRequestLine;
}

ClientState HttpConnection::readHeaders() {
  const unsigned long timeoutTime = 1;
  const unsigned long timeoutTimeLong = 10 * timeoutTime;
  unsigned int passBytes = 0;
  while (clientAvailable(_client) && passBytes < MAX_BYTES_PER_PASS) {
    int ch = clientRead(_client);
    if (ch < 0) break;
    char c = (char) ch;
    ++passBytes;
    if (++_headerBytes > MAX_TOTAL_HEADER_BYTES) {
      _bufferLen = 0;
      _buffer[0] = '\0';
      _lastWasCr = false;
      closeConnection = true;
      stream = false;
      file = nullptr;
      api = nullptr;
      code = RequestHeaderFieldsTooLargeReturnCode;
      return SendHeader;
    }
    if (_lastWasCr) {
      _lastWasCr = false;
      if (c != '\n') {
        _bufferLen = 0;
        _buffer[0] = '\0';
        closeConnection = true;
        stream = false;
        if (file && file->isOpen()) file->close();
        file = nullptr;
        api = nullptr;
        code = BadRequestReturnCode;
        return SendHeader;
      }
    } else if (c == '\r') {
      _lastWasCr = true;
      continue;
    }
    if (c == '\n') {
      _buffer[_bufferLen] = '\0';
      if (_bufferLen == 0) {
        _bufferLen = 0;
        _buffer[0] = '\0';
        if (stream)
          _client->setTimeout(timeoutTimeLong);
        else
          _client->setTimeout(timeoutTime);
        return ReadingBody; // end of headers
      }
      String line(_buffer);
      line.trim();
      _bufferLen = 0;
      _buffer[0] = '\0';
#ifdef DEBUG_SERVER
      DBG_PRINTLNS(line);
#endif
      int colon = line.indexOf(':');
      if (colon > 0) {
        String key = line.substring(0, colon);
        String val = line.substring(colon + 1);
        key.trim();
        val.trim();
        key.toLowerCase();
        if (key == "content-length") {
          const char* p = val.c_str();
          if (*p == '\0') {
            closeConnection = true;
            stream = false;
            if (file && file->isOpen()) file->close();
            file = nullptr;
            api = nullptr;
            code = BadRequestReturnCode;
            return SendHeader;
          }
          unsigned long parsed = 0;
          bool overflow = false;
          while (*p != '\0') {
            if (!isdigit((unsigned char) *p)) {
              closeConnection = true;
              stream = false;
              if (file && file->isOpen()) file->close();
              file = nullptr;
              api = nullptr;
              code = BadRequestReturnCode;
              return SendHeader;
            }
            unsigned int digit = (unsigned int) (*p - '0');
            if (parsed > ((unsigned long) INT_MAX - digit) / 10UL) {
              overflow = true;
              break;
            }
            parsed = parsed * 10UL + digit;
            ++p;
          }
          if (overflow || (api != nullptr && parsed > (unsigned long) api->getAPI()->body_.capacity())) {
            closeConnection = true;
            stream = false;
            if (file && file->isOpen()) file->close();
            file = nullptr;
            api = nullptr;
            code = PayloadTooLargeReturnCode;
            return SendHeader;
          }
          requestContentLength = (int) parsed;
          bytesRecieved = 0;
        } else if (key == "content-type") {
          contentType = val;
          printableContentType = isPrintableTextContentType(contentType);
        } else if ((key == "connection") && (val == "keep-alive"))
          closeConnection = false;
        else if ((key == "accept") && (parseAcceptHeader(val) == ACCEPT_TEXT_EVENT_STREAM)) {
          stream = true;
          closeConnection = false;
        }
        if (api) api->getAPI()->metaHeaders_.set(key.c_str(), val.c_str());
      }
      continue;
    }
    if (_bufferLen >= MAX_HTTP_LINE_LEN) {
      _bufferLen = 0;
      _buffer[0] = '\0';
      closeConnection = true;
      stream = false;
      file = nullptr;
      api = nullptr;
      code = RequestHeaderFieldsTooLargeReturnCode;
      return SendHeader;
    }
    _buffer[_bufferLen++] = c;
    _buffer[_bufferLen] = '\0';
  }
  return ReadingHeaders;
}

ClientState HttpConnection::readBody() {
  // Separate read and write paths cleanly
  responseContentLength = 0;
  if (isReadMethod(method)) {
    if (requestContentLength > 0) {
      closeConnection = true;
      stream = false;
      if (file && file->isOpen()) file->close();
      file = nullptr;
      api = nullptr;
      code = BadRequestReturnCode;
      return SendHeader;
    }
    if (api) api->processAPIRead();
    responseContentLength = file ? file->available() : 0;
    code = OkReturnCode;
    return SendHeader;
  }

  // Write method (e.g., POST)
  if (requestContentLength > 0) {
    Timer t;
    t.setRefreshMilli(10);
    t.reset();
    unsigned int passBytes = 0;
    while (!t.expired() && passBytes < MAX_BODY_BYTES_PER_PASS && clientConnected(_client) &&
           clientAvailable(_client) && bytesRecieved < requestContentLength) {
      char buf[128];
      unsigned int remaining = (unsigned int) (requestContentLength - bytesRecieved);
      unsigned int budget = MAX_BODY_BYTES_PER_PASS - passBytes;
      unsigned int need = (unsigned int) sizeof(buf);
      if (remaining < need) need = remaining;
      if (budget < need) need = budget;
      int n = clientRead(_client, buf, need);
      if (n <= 0) break;
      _requestStartMs = millis();
      passBytes += (unsigned int) n;
#ifdef DEBUG_SERVER
      if (printableContentType) {
        String writeDBG = String(buf, n);
        DBG_PRINT(writeDBG);
      }
#endif
      size_t written = file->write((const unsigned char*) buf, (size_t) n);
      if (written != (size_t) n) {
        closeConnection = true;
        stream = false;
        file->close();
        file = nullptr;
        api = nullptr;
        code = PayloadTooLargeReturnCode;
        return SendHeader;
      }
      bytesRecieved += n;
    }
    if (bytesRecieved >= requestContentLength) {
#ifdef DEBUG_SERVER
      if (printableContentType) DBG_PRINTLN();
#endif
      bool parseOk = true;
      if (api) parseOk = api->processAPIWrite();
      if (file && file->isOpen()) file->close();
      file = nullptr;
      code = parseOk ? AcceptedReturnCode : BadRequestReturnCode;
      return SendHeader;
    }
  } else {
    // Write request with no body
    bool parseOk = true;
    if (api) parseOk = api->processAPIWrite();
    if (file && file->isOpen()) file->close();
    file = nullptr;
    code = parseOk ? AcceptedReturnCode : BadRequestReturnCode;
    return SendHeader;
  }
  _bufferLen = 0;
  _buffer[0] = '\0';
  return ReadingBody;
}

ClientState HttpConnection::sendHeader() {
  bool headerOk = false;
  if (stream) {
    headerOk = sendHttpHeader(_client, OkReturnCode, "text/event-stream", 0, false, false);
    if (!headerOk) {
      clearStateMachine();
      clientClose(_client);
      return CompleteClientConnection;
    }
    return StreamMode;
  } else if (file != nullptr) {
    printableContentType = isPrintableTextContentType(contentTypeFromPath(file->name()));
    if (api)
      headerOk = sendHttpHeader(_client, code, api->contentType(), responseContentLength, closeConnection);
    else
      headerOk =
          sendHttpHeader(_client, code, contentTypeFromPath(file->name()), responseContentLength, closeConnection);
  } else {
    headerOk = sendHttpHeader(_client, code, "text/plain");
  }
  if (!headerOk) {
    clearStateMachine();
    clientClose(_client);
    return CompleteClientConnection;
  }
  return KeepAlive;
}

static char fileBuffer[BUFFER_SIZE];
static bool transferFileChunkToClient(Client* client, DigitalFile* file, bool printable) {
  if (file == nullptr || file->available() == 0) return true;
  unsigned int chunkLimit = (BUFFER_SIZE > 512) ? 512 : BUFFER_SIZE;
  unsigned int avail = (unsigned int) file->available();
  unsigned int toRead = (avail < chunkLimit) ? avail : chunkLimit;
  int bytes = file->readBytes(fileBuffer, toRead);
  if (bytes <= 0) return true;
  unsigned int written = clientWrite(client, fileBuffer, (unsigned int) bytes, 20);
#ifdef DEBUG_SERVER
  if (printable && written > 0) {
    String write = String(fileBuffer, written);
    DBG_PRINT(write);
  }
#endif
  return written == (unsigned int) bytes;
}

ClientState HttpConnection::processClient() {
  if (file != nullptr && isReadMethod(method)) {
    if (method != HTTP_HEAD && file->available() > 0) {
      if (!transferFileChunkToClient(_client, file, printableContentType)) {
        clearStateMachine();
        clientClose(_client);
        return CompleteClientConnection;
      }
      if (file->available() > 0) {
        return KeepAlive; // yield to other clients between chunks
      }
    }
    if (file->isOpen()) file->close();
  } // else reading the body has already written to the file.

  if (!closeConnection) {
    clearStateMachine();
    return StartClientConnection;
  }
  clearStateMachine();
  clientClose(_client);
  return CompleteClientConnection;
}

ClientState HttpConnection::processStream() {
  if (file != nullptr && isReadMethod(method) && file->available() > 0) {
    if (!transferFileChunkToClient(_client, file, printableContentType)) {
      clearStateMachine();
      clientClose(_client);
      return CompleteClientConnection;
    }
  }
  return StreamMode;
}