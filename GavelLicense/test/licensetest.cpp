#include "../../GavelTask/src/taskclass.cpp"
#include "../../GavelUtil/src/datastructure.cpp"
#include "../../GavelUtil/src/lock.cpp"
#include "../../GavelUtil/src/stringutils.cpp"
#include "../../GavelUtil/src/timer.cpp"
#include "../src/GavelLicense.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

unsigned long micros() {
  return 0;
}

int main() {
  License lic;
  assert(strcmp(lic.getName(), "License") == 0);
  assert(!lic.runTask()); // License disables periodic runTask in ctor
  assert(lic.setupTask(nullptr));
  assert(lic.executeTask());

  // Add by index
  assert(lic.addLibrary(ARDUINOJSON_INDEX));
  assert(lic.addLibrary(GAVEL_LIBRARIES_INDEX));
  assert(!lic.addLibrary(LIBRARY_COUNT)); // out of range

  // Add custom library & null checks
  assert(!lic.addLibrary(nullptr, "1.0", "MIT", "https://example.com"));
  assert(lic.addLibrary("CustomLib", "1.2.3", "MIT", "https://example.com"));

  // JSON output
  JsonDocument doc = lic.createJson();
  assert(static_cast<int>(doc["countLibrary"]) == 3);
  assert(!lic.parseJson(doc));

  // Terminal commands ("lib" and "library")
  TerminalCommand termCmd;
  lic.addCmd(&termCmd);
  assert(termCmd.cmds.size() == 2);
  assert(termCmd.cmds[0].cmd == "lib");
  assert(termCmd.cmds[1].cmd == "library");

  OutputInterface term;
  termCmd.cmds[0].fn(&term);
  assert(term.lines.size() >= 4); // 3 rows + "All Libraries"

  // "library" with missing/invalid param
  term.lines.clear();
  termCmd.cmds[1].fn(&term);
  assert(term.lines[0] == "INVALID_PARAM");

  // "library 1"
  term.lines.clear();
  term.nextParam = "1";
  term.hasParam = true;
  termCmd.cmds[1].fn(&term);
  assert(term.lines.size() >= 4);
  assert(term.lines[0].find("ArduinoJson") != std::string::npos);

  printf("licensetest passed\n");
  return 0;
}
