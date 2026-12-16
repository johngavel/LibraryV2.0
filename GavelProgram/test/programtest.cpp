#include "../src/program.cpp"

#include "../../GavelUtil/src/stringbuilder.cpp"
#include "../../GavelUtil/src/stringutils.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>

const char* ProgramInfo::AppName = "TestApp";
const char* ProgramInfo::ShortName = "TA";
const unsigned char ProgramInfo::ProgramNumber = 7;
const unsigned char ProgramInfo::MajorVersion = 2;
const unsigned char ProgramInfo::MinorVersion = 3;
const char* ProgramInfo::AuthorName = "Gavel";

unsigned long micros() {
  return 0;
}

int main() {
  // stringHardware
  assert(strcmp(stringHardware(HW_RP2040_ZERO), "Waveshare RP2040 Zero") == 0);
  assert(strcmp(stringHardware(HW_RASPBERRYPI_PICO), "Raspberry Pi Pico") == 0);
  assert(strcmp(stringHardware(HW_RASPBERRYPI_PICOW), "Raspberry Pi Pico W") == 0);
  assert(strcmp(stringHardware(HW_GAVEL_MINI_PICO_ETH), "Gavel Mini Pico - Ethernet") == 0);
  assert(strcmp(stringHardware(HW_UNKNOWN), "Unknown") == 0);
  assert(ProgramInfo::hw_type == HW_RASPBERRYPI_PICO);

  // ProgramMemory init, indexing, conflict detection
  ProgramMemory pm;
  assert(pm.size() == 4);
  assert(strcmp(pm.getName(), "Program") == 0);
  pm.initMemory();
  assert(pm[0] == 7 && pm[1] == 2 && pm[2] == 3 && pm[3] == 0);
  const ProgramMemory& cpm = pm;
  assert(cpm[1] == 2);

  pm.updateExternal();
  assert(!pm.getConflict());

  pm[0] = 99;
  pm.updateExternal();
  assert(pm.getConflict());

  pm.initMemory();
  pm.updateExternal();
  assert(!pm.getConflict());

  // printData & banner
  OutputInterface term;
  pm.printData(&term);
  assert(!term.lines.empty());
  assert(term.lines[0].find("Program: 7 Version: 2.3") != std::string::npos);

  term.lines.clear();
  banner(nullptr); // safe null check
  banner(&term);
  assert(term.lines.size() >= 8);

  // createJson & parseJson
  JsonDocument doc = pm.createJson();
  assert(strcmp(static_cast<const char*>(doc["product"]), "TestApp") == 0);
  assert(static_cast<int>(doc["program"]) == 7);
  assert(!pm.parseJson(doc));

  printf("programtest passed\n");
  return 0;
}
