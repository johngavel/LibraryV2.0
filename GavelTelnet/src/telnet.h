#ifndef __GAVEL_TELNET_CLASS_H
#define __GAVEL_TELNET_CLASS_H

#include "networkinterface.h"

#include <GavelTask.h>
#include <Terminal.h>

class TelnetModule : public Task {
public:
  TelnetModule();
  void configure(VirtualServer* __server, const char* __promptString, void (*function)(OutputInterface*)) {
    server = __server;
    memset(promptString, 0, sizeof(promptString));
    if (__promptString) strncpy(promptString, __promptString, sizeof(promptString) - 1);
    bannerFunction = function;
  };
  virtual void addCmd(TerminalCommand* __termCmd) override;
  virtual void reservePins(BackendPinSetup* pinsetup) override {};
  virtual bool setupTask(OutputInterface* __terminal) override;
  virtual bool executeTask() override;

  VirtualServer* getServer() { return server; };

private:
  Terminal* terminal_;
  Client* client;
  bool clientConnected;
  VirtualServer* server;
  void closeTelnet(OutputInterface* terminal);
  void (*bannerFunction)(OutputInterface*) = nullptr;
  char promptString[20];
};

#endif // __GAVEL_TELNET_CLASS_H
