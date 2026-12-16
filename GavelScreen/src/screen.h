#ifndef __GAVEL_SCREEN_CLASS_H
#define __GAVEL_SCREEN_CLASS_H

// #define SSD1306_NO_SPLASH

#include <Adafruit_SSD1306.h>
#include <GavelTask.h>

#define SCREEN_LINES 8

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
// The pins for I2C are defined by the Wire-library.
// On an arduino UNO:       A4(SDA), A5(SCL)
// On an arduino MEGA 2560: 20(SDA), 21(SCL)
// On an arduino LEONARDO:   2(SDA),  3(SCL), ...
#define OLED_RESET -1       // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32

typedef enum { JAXSON, DRAGON, LIGHT, VUMETER, GAVEL, BITMAP_LENGTH } BITMAP;

class ScreenInterface {
public:
  virtual void setScreen(String line1 = "", String line2 = "", String line3 = "", String line4 = "", String line5 = "",
                         String line6 = "", String line7 = "", String line8 = "") = 0;
  virtual void setScreen(BITMAP bitmap, String caption) = 0;
  virtual void setScreen(unsigned char* bitmap, String caption, unsigned long width, unsigned long height) = 0;
  virtual void setSplashScreen(BITMAP bitmap, String caption) = 0;
  virtual Adafruit_SSD1306* getDisplay() = 0;
  virtual unsigned char* getBitmap(BITMAP bitmap) = 0;
};

class RefreshScreen {
public:
  virtual void screen() = 0;
  unsigned long refresh;
  void setScreen(ScreenInterface* __display) { display = __display; };
  ScreenInterface* getScreen() { return display; };

private:
  ScreenInterface* display = nullptr;
};

class Screen : public Task, public ScreenInterface, public Hardware {
public:
  Screen();
  virtual void addCmd(TerminalCommand* __termCmd) override;
  virtual void reservePins(BackendPinSetup* pinsetup) override;
  virtual bool setupTask(OutputInterface* __terminal) override;
  virtual bool executeTask() override;

  void setRefreshScreen(RefreshScreen* __refreshScreen, unsigned long __refresh) {
    if (__refreshScreen == nullptr) return;
    refreshScreen = __refreshScreen;
    refreshScreen->refresh = (__refresh == 0) ? 1 : __refresh;
    refreshScreen->setScreen(this);
  };
  virtual void setScreen(String line1 = "", String line2 = "", String line3 = "", String line4 = "", String line5 = "",
                         String line6 = "", String line7 = "", String line8 = "") override;
  virtual void setScreen(BITMAP bitmap, String caption) override;
  virtual void setScreen(unsigned char* bitmap, String caption, unsigned long width, unsigned long height) override;
  virtual void setSplashScreen(BITMAP bitmap, String caption) override {
    splashScreen = bitmap;
    splashCaption = caption;
  };
  virtual Adafruit_SSD1306* getDisplay() override { return &display; };
  virtual unsigned char* getBitmap(BITMAP bitmap) override;
  virtual bool isWorking() const override { return hardwareStatus; };

private:
  Adafruit_SSD1306 display;
  void beginScreen();
  void printLnScreen(String line);
  void printLnScreen() { printLnScreen(""); };
  void endScreen();
  void setScreen(BITMAP bitmap);
  void setScreen(unsigned char* bitmap, unsigned long width, unsigned long height);
  void setCaption(String caption);

  Mutex screenAccess;

  RefreshScreen* refreshScreen = nullptr;
  void bitmap(OutputInterface* terminal);
  bool hardwareStatus = false;
  BITMAP splashScreen = JAXSON;
  String splashCaption = "";
};

#endif // __GAVEL_SCREEN_CLASS_H
