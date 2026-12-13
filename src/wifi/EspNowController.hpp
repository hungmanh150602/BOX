#ifndef ESPNOW_CONTROLLER_HPP
#define ESPNOW_CONTROLLER_HPP

#include <Arduino.h>

typedef struct __attribute__((packed))
{
  int value;
} ESPNowMessage;

void initializeEspNow();
bool handleVoiceCommand(const String &transcript);

#endif // ESPNOW_CONTROLLER_HPP
