#include "telnet.h"

#include <GavelSPIWire.h>

TelnetModule::TelnetModule() : Task("Telnet") {
  setRefreshMilli(10);
  client = nullptr;
  terminal_ = nullptr;
  clientConnected = false;
  server = nullptr;
  bannerFunction = nullptr;
  memset(promptString, 0, sizeof(promptString));
  strncpy(promptString, "telnet:\\>", sizeof(promptString) - 1);
}

void TelnetModule::addCmd(TerminalCommand* __termCmd) {
  if (__termCmd)
    __termCmd->addCmd("exit", "", "Closes the Telnet Session.",
                      [this](TerminalLibrary::OutputInterface* terminal) { closeTelnet(terminal); });
}

bool TelnetModule::setupTask(OutputInterface* __terminal) {
  if (server == nullptr) {
    if (__terminal) __terminal->println(ERROR, "Telnet server unconfigured");
    return false;
  }
  spiWire.wireTake();
  server->begin();
  spiWire.wireGive();
  return true;
}

bool TelnetModule::executeTask() {
  if (server == nullptr) return false;
  if (!clientConnected) {
    spiWire.wireTake();
    client = server->accept();
    spiWire.wireGive();
    if (client && ::clientConnected(client)) {
      clientConnected = true;
      if (terminal_ == nullptr) {
        terminal_ = new Terminal(client);
        terminal_->setup();
        terminal_->setEcho(true);
        terminal_->setColor(true);
        if (bannerFunction) terminal_->setBannerFunction(bannerFunction);
        terminal_->setPromptString(promptString);
        terminal_->setTerminalName("Telnet");
      } else {
        terminal_->setStream(client);
      }
      DBG_REGISTER(terminal_);
      spiWire.wireTake();
      client->print("\x1B[?25h");
      client->print("\xFF\xFB\x01");
      client->println("Starting Telnet Session.");
      terminal_->banner();
      terminal_->prompt();
      client->flush();
      spiWire.wireGive();
    }
  } else {
    if (client && ::clientConnected(client)) {
      spiWire.wireTake();
      terminal_->loop();
      if (client) client->flush();
      spiWire.wireGive();
      if (!clientConnected && client) {
        DBG_DEREGISTER(terminal_);
        clientClose(client);
        client = nullptr;
      }
    } else {
      clientConnected = false;
      DBG_DEREGISTER(terminal_);
      if (client) {
        clientClose(client);
        client = nullptr;
      }
    }
  }
  return true;
}

void TelnetModule::closeTelnet(OutputInterface* terminal) {
  if (terminal && terminal == terminal_) {
    terminal->println(INFO, "Closing Telnet Session.");
    if (client) client->flush();
    clientConnected = false;
  } else if (terminal) {
    terminal->println(ERROR, "Not supported on this terminal.");
    terminal->prompt();
  }
}
