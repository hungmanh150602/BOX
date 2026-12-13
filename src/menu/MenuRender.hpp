#ifndef MENU_RENDER_HPP
#define MENU_RENDER_HPP

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "config/Config.h"

extern Adafruit_SSD1306 oled;
extern bool oledReady;

void showMessage(const String &line1, const String &line2 = "");
void renderCurrentScreen();
void enterState(AppState nextState);

#endif // MENU_RENDER_HPP