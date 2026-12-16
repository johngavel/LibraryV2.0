#include "eeprom.h"

#include <GavelI2CWire.h>

// #define FULL_DATA_SIZE I2C_DEVICESIZE_24LC16 / 8
// #define FULL_DATA_SIZE I2C_DEVICESIZE_24LC256 / 8
typedef struct {
  unsigned short id;
  unsigned short size;
  unsigned char spare[4];
} DataStruct;

typedef union {
  DataStruct dataStruct;
  unsigned char memoryBuffer[sizeof(DataStruct)];
} DataHeader;

EEpromMemory::EEpromMemory() : Task("EEPromMemory"), Hardware("EEPromMemory") {}

void EEpromMemory::configure(unsigned long size) {
  memorySize = size;
}

void EEpromMemory::addCmd(TerminalCommand* __termCmd) {
  if (__termCmd)
    __termCmd->addCmd("wipe", "", "Wipe and Initialize EEPROM Memory",
                      [this](TerminalLibrary::OutputInterface* terminal) { wipe(terminal); });
  if (__termCmd)
    __termCmd->addCmd("mem", "", "Contents of Flash Memory",
                      [this](TerminalLibrary::OutputInterface* terminal) { mem(terminal); });
  if (__termCmd)
    __termCmd->addCmd("raw", "", "Raw Contents of Flash Memory",
                      [this](TerminalLibrary::OutputInterface* terminal) { raw(terminal); });
}

void EEpromMemory::reservePins(BackendPinSetup* pinsetup) {
  if (pinsetup != nullptr) { i2cWire.reservePins(pinsetup); }
}

bool EEpromMemory::setupTask(OutputInterface* __terminal) {
  StringBuilder sb;
  unsigned long fullDataSize = memorySize;
  terminal = __terminal;

  setRefreshMilli(500);
  dataSize = 0;
  for (unsigned long i = 0; i < dataList.count(); i++) {
    dataSize += sizeof(DataHeader);
    dataSize += (getData(i))->size();
  }
  if (memorySize == 0) { terminal->println(ERROR, "EEPROM Memory Chip Unconfigured. "); }
  if (dataSize > fullDataSize) {
    sb + "EEPROM Data Structure is too large: " + dataSize + "/" + fullDataSize;
    terminal->println(ERROR, sb.c_str());
    sb.clear();
    dataSize = fullDataSize;
  }
  i2cWire.wireTake();
  i2c_eeprom = new I2C_eeprom(0x50, memorySize, i2cWire.getWire());
  i2c_eeprom->begin();
  status = i2c_eeprom->isConnected();
  i2cWire.wireGive();
  runTimer(status);
  readEEPROM();
  if (!status) terminal->println(ERROR, "EEPROM Not Connected");
  if (getNumberOfData() == 0) { terminal->println(WARNING, "No User Data Available!"); }
  return status;
}

bool EEpromMemory::executeTask() {
  bool updated = false;
  for (unsigned long dataIndex = 0; dataIndex < dataList.count(); dataIndex++) {
    IMemory* data = getData(dataIndex);
    if (data->getInternal()) { updated = true; }
  }

  if (updated) { forceWrite(); }
  return true;
}

void EEpromMemory::forceWrite() {
  // if (terminal) terminal->println(WARNING, "Writing to EEPROM.");
  writeEEPROM();
}

unsigned long EEpromMemory::getLength() {
  return dataSize;
}

byte EEpromMemory::readEEPROMbyte(unsigned long address) {
  if (i2c_eeprom == nullptr || address >= memorySize) return 0xFF;
  return i2c_eeprom->readByte(address);
}

bool EEpromMemory::writeEEPROMbyte(unsigned long address, byte value) {
  if (i2c_eeprom == nullptr || address >= memorySize) {
    if (terminal) {
      StringBuilder sb;
      sb + "EEPROM address out of range: " + address + " / " + memorySize;
      terminal->println(ERROR, sb.c_str());
    }
    return false;
  }
  if (!i2c_eeprom->isConnected()) {
    if (terminal) terminal->println(ERROR, "EEPROM not connected during write");
    return false;
  }
  if (!i2c_eeprom->updateByteVerify(address, value)) {
    if (terminal) {
      StringBuilder sb;
      sb + "Error in Writing EEPROM " + address + " = " + value;
      terminal->println(ERROR, sb.c_str());
    }
    return false;
  }
  return true;
}

void EEpromMemory::readEEPROM() {
  if (status) {
    i2cWire.wireTake();
    unsigned long eepromIndex = 0;
    for (unsigned long dataIndex = 0; dataIndex < dataList.count(); dataIndex++) {
      DataHeader dataHeader;
      IMemory* data = getData(dataIndex);
      if (eepromIndex > memorySize || sizeof(DataHeader) > (memorySize - eepromIndex)) {
        data->initMemory();
        data->updateExternal();
        if (terminal) terminal->println(ERROR, "EEPROM capacity exceeded while reading segment header");
        break;
      }
      for (unsigned long i = 0; i < sizeof(DataHeader); i++)
        dataHeader.memoryBuffer[i] = readEEPROMbyte(eepromIndex + i);
      eepromIndex += sizeof(DataHeader);
      if ((dataHeader.dataStruct.id == data->getId()) && (dataHeader.dataStruct.size == data->size()) &&
          (data->size() <= (memorySize - eepromIndex))) {
        for (unsigned long i = 0; i < data->size(); i++) (*data)[i] = readEEPROMbyte(eepromIndex + i);
        data->setInternal(false);
        eepromIndex += data->size();
      } else {
        StringBuilder sb;
        unsigned long segmentSize = dataHeader.dataStruct.size;
        sb + "Invalid Data Segment in EEPROM <" + dataHeader.dataStruct.id + "/" + data->getId() + "> for " +
            data->getName();
        sb + "Size <" + dataHeader.dataStruct.size + "/" + data->size() + "> ";
        data->initMemory();
        data->updateExternal();
        if (terminal) terminal->println(ERROR, sb.c_str());
        if ((segmentSize == 0) || (segmentSize > memorySize)) { segmentSize = data->size(); }
        eepromIndex = (segmentSize > (memorySize - eepromIndex)) ? memorySize : (eepromIndex + segmentSize);
      }
    }
    i2cWire.wireGive();
  } else {
    for (unsigned long dataIndex = 0; dataIndex < dataList.count(); dataIndex++) {
      IMemory* data = getData(dataIndex);
      data->initMemory();
    }
  }
}

void EEpromMemory::writeEEPROM() {
  if (getTimerRun()) {
    i2cWire.wireTake();
    unsigned long eepromIndex = 0;
    for (unsigned long dataIndex = 0; dataIndex < dataList.count(); dataIndex++) {
      DataHeader dataHeader;
      memset(dataHeader.memoryBuffer, 0, sizeof(DataHeader));
      IMemory* data = getData(dataIndex);
      if (eepromIndex > memorySize || sizeof(DataHeader) > (memorySize - eepromIndex) ||
          data->size() > (memorySize - eepromIndex - sizeof(DataHeader))) {
        if (terminal) terminal->println(ERROR, "EEPROM capacity exceeded during write");
        break;
      }
      dataHeader.dataStruct.id = data->getId();
      dataHeader.dataStruct.size = data->size();
      bool writeOk = true;
      for (unsigned long i = 0; i < sizeof(DataHeader); i++) {
        if (!writeEEPROMbyte(eepromIndex + i, dataHeader.memoryBuffer[i])) writeOk = false;
      }
      eepromIndex += sizeof(DataHeader);
      for (unsigned long i = 0; i < data->size(); i++) {
        if (!writeEEPROMbyte(eepromIndex + i, (*data)[i])) writeOk = false;
      }
      if (writeOk) data->setInternal(false);
      eepromIndex += data->size();
    }
    i2cWire.wireGive();
  }
}

void EEpromMemory::reinitializeMemory() {
  for (unsigned long dataIndex = 0; dataIndex < dataList.count(); dataIndex++) {
    IMemory* data = getData(dataIndex);
    data->initMemory();
    data->updateExternal();
  }
}

void EEpromMemory::wipe(OutputInterface* terminal) {
  reinitializeMemory();
  terminal->println((getTimerRun()) ? PASSED : FAILED, "EEPROM Initialize Memory Complete.");
  terminal->prompt();
}

void EEpromMemory::mem(OutputInterface* terminal) {
  StringBuilder sb;
  sb + "EEPROM Size: " + getLength() + "/" + getMemorySize() + " bytes.";
  terminal->println(INFO, sb.c_str());
  sb.clear();
  if (dataList.count() != 0) {
    for (unsigned long dataIndex = 0; dataIndex < dataList.count(); dataIndex++) {
      IMemory* data = getData(dataIndex);
      sb = data->getName();
      sb + " Data ID: " + data->getId() + " Data Size: " + data->size();
      terminal->println(PROMPT, sb.c_str());
      sb.clear();
      data->printData(terminal);
    }
  } else {
    terminal->println(WARNING, "No User Data Available!");
  }
  terminal->println();
  terminal->prompt();
}

#define BYTES_PER_LINE 16

static void hexLine(char* string, unsigned long stringSize, unsigned char* valueBuffer, unsigned long valueSize) {
  char hexString[4];
  if (((valueSize * 3) + 1) > stringSize) return;
  memset(string, 0, stringSize);
  StringBuilder sb;
  for (unsigned long i = 0; i < valueSize; i++) {
    hexByteString(valueBuffer[i], hexString, sizeof(hexString));
    sb + hexString + " ";
  }
  strncpy(string, sb.c_str(), stringSize - 1); // minimal safety: ensure null-termination
  string[stringSize - 1] = '\0';
}

// CHANGED: add 'count' so we can print less than BYTES_PER_LINE for the tail
static void printHexLine(OutputInterface* terminal, unsigned char* buffer, unsigned long lineNumber,
                         unsigned long count) {
  char string[80];
  char addrPrefix[16];

  hexLine(string, sizeof(string), buffer, count);
  snprintf(addrPrefix, sizeof(addrPrefix), "0x%04lX: ", lineNumber);
  terminal->print(HELP, addrPrefix);
  terminal->println(INFO, string);
}

void EEpromMemory::raw(OutputInterface* terminal) {
  StringBuilder sb;
  unsigned long dumpSize = (dataSize > memorySize) ? memorySize : dataSize;
  unsigned long lines = (dumpSize / BYTES_PER_LINE);
  unsigned long remainder = (dumpSize % BYTES_PER_LINE);

  terminal->println(HELP, "EEPROM Raw Contents");
  sb + dumpSize;
  terminal->println(HELP, "Data Size: ", sb.c_str());

  unsigned char lineBuf[BYTES_PER_LINE];
  for (unsigned long i = 0; i < lines; i++) {
    unsigned long baseAddr = i * BYTES_PER_LINE;
    i2cWire.wireTake();
    for (unsigned long j = 0; j < BYTES_PER_LINE; j++) { lineBuf[j] = readEEPROMbyte(baseAddr + j); }
    i2cWire.wireGive();
    printHexLine(terminal, lineBuf, baseAddr, BYTES_PER_LINE);
  }

  if (remainder > 0) {
    unsigned long baseAddr = lines * BYTES_PER_LINE;
    i2cWire.wireTake();
    for (unsigned long j = 0; j < remainder; j++) { lineBuf[j] = readEEPROMbyte(baseAddr + j); }
    i2cWire.wireGive();
    printHexLine(terminal, lineBuf, baseAddr, remainder);
  }

  terminal->println();
  terminal->prompt();
}

/**
 * Merge all key/value pairs from src into dst.
 * - Later values overwrite earlier ones (simple policy).
 * - Null values in src are ignored.
 * - Handles nested objects recursively.
 * - Arrays are replaced (not appended) for simplicity.
 */
static inline void mergeJsonObjects(JsonObject dst, JsonObjectConst src) {
  for (JsonPairConst kvp : src) {
    JsonVariantConst val = kvp.value();
    if (val.isNull()) continue;

    if (val.is<JsonObject>()) {
      // Merge nested object recursively
      JsonObject subDst = dst[kvp.key().c_str()].to<JsonObject>();
      mergeJsonObjects(subDst, val.as<JsonObjectConst>());
    } else {
      // Scalars and arrays: overwrite
      dst[kvp.key().c_str()] = val;
    }
  }
}

JsonDocument EEpromMemory::createJson() {
  JsonDocument doc;

  JsonObject merged = doc.to<JsonObject>();

  const unsigned long n = getNumberOfData();
  for (unsigned long i = 0; i < n; ++i) {
    auto* item = getData(i);
    if (!item) continue;

    JsonDocument part = item->createJson();
    if (!part.is<JsonObject>()) continue;

    mergeJsonObjects(merged, part.as<JsonObjectConst>());
  }

  return doc;
}

bool EEpromMemory::parseJson(JsonDocument& doc) {
  const unsigned long n = getNumberOfData();
  if (n == 0) return true;
  bool anyParsed = false;
  for (unsigned long i = 0; i < n; ++i) {
    auto* item = getData(i);
    if (!item) continue;
    if (item->parseJson(doc)) anyParsed = true;
  }
  return anyParsed;
}
