#include "EspNowController.hpp"
#include "config/Config.h"
#include "menu/MenuRender.hpp"
#include <WiFi.h>
#include <esp_now.h>
#include <cstring>

static bool espNowReady = false;

struct VoiceCommand
{
  const char *phrase;
  int value;
};

static const VoiceCommand VOICE_COMMANDS[] = {
    {"bật bơm", 1},
    {"tắt bơm", 0},
};

static bool isReceiverMacConfigured()
{
  bool allZero = true;
  bool allBroadcast = true;

  for (uint8_t byte : ESP_NOW_RECEIVER_MAC)
  {
    allZero = allZero && byte == 0;
    allBroadcast = allBroadcast && byte == 0xFF;
  }

  return !allZero && !allBroadcast && (ESP_NOW_RECEIVER_MAC[0] & 0x01) == 0;
}

void initializeEspNow()
{
  if (!isReceiverMacConfigured())
  {
    // Serial.println("ESP-NOW disabled: configure the receiver MAC in Config.cpp.");
    return;
  }

  if (esp_now_init() != ESP_OK)
  {
    // Serial.println("ESP-NOW initialization failed.");
    return;
  }

  esp_now_peer_info_t peerInfo = {};
  std::memcpy(peerInfo.peer_addr, ESP_NOW_RECEIVER_MAC, sizeof(ESP_NOW_RECEIVER_MAC));
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK)
  {
    // Serial.println("ESP-NOW receiver peer registration failed.");
    return;
  }

  espNowReady = true;
  // Serial.println("ESP-NOW receiver peer ready.");
  showMessage("ESP-NOW ready", "Receiver peer registered.");
  delay(2000);
}

bool handleVoiceCommand(const String &transcript)
{
  String command = transcript;
  command.trim();

  int commandValue = 0;
  bool commandRecognized = false;
  for (const VoiceCommand &voiceCommand : VOICE_COMMANDS)
  {
    if (command.equalsIgnoreCase(voiceCommand.phrase))
    {
      commandValue = voiceCommand.value;
      commandRecognized = true;
      break;
    }
  }

  if (!commandRecognized)
    return false;

  if (!espNowReady)
  {
    // Serial.println("Voice command recognized, but ESP-NOW is not ready.");
    return false;
  }

  ESPNowMessage message = {};
  message.value = commandValue;
  if (esp_now_send(ESP_NOW_RECEIVER_MAC,
                   reinterpret_cast<const uint8_t *>(&message),
                   sizeof(message)) != ESP_OK)
  {
    // Serial.println("Failed to queue ESP-NOW voice command.");
    return false;
  }

  // Serial.print("ESP-NOW pump command queued: value=");
  // Serial.println(message.value);
  showMessage("ESP-NOW sent:", command);
  delay(2000);
  return true;
}
