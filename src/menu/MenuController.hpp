#ifndef MENU_CONTROLLER_HPP
#define MENU_CONTROLLER_HPP

#include "config/Config.h"

extern AppState appState;
extern int selectedMainMenu;
extern volatile bool longPressActive;

void processButtonEvent(ButtonEvent event);

#endif // MENU_CONTROLLER_HPP