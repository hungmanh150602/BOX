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
  const char *receiverId;
};

static const VoiceCommand VOICE_COMMANDS[] = {
    {"bật bơm", 1, "pump"},
    {"tắt bơm", 0, "pump"},
};

static const EspNowReceiver *findReceiver(const char *receiverId)
{
  for (const EspNowReceiver &receiver : appConfig.espNowReceivers)
  {
    if (receiver.id == receiverId)
    {
      return &receiver;
    }
  }
  return nullptr;
}

void initializeEspNow()
{
  for (const VoiceCommand &voiceCommand : VOICE_COMMANDS)
  {
    if (findReceiver(voiceCommand.receiverId) == nullptr)
    {
      showMessage("Loi ESP-NOW", "Thieu receiver ID");
      return;
    }
  }

  if (esp_now_init() != ESP_OK)
  {
    showMessage("Loi ESP-NOW", "Khoi tao that bai");
    return;
  }

  for (const EspNowReceiver &receiver : appConfig.espNowReceivers)
  {
    esp_now_peer_info_t peerInfo = {};
    std::memcpy(peerInfo.peer_addr, receiver.mac, sizeof(receiver.mac));
    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
      showMessage("Loi ESP-NOW", "Khong them duoc peer");
      return;
    }
  }

  espNowReady = true;
  // showMessage("ESP-NOW ready", "Peers registered");
  delay(2000);
}

bool handleVoiceCommand(const String &transcript)
{
  String command = transcript;
  command.trim();

  const VoiceCommand *matchedCommand = nullptr;
  for (const VoiceCommand &voiceCommand : VOICE_COMMANDS)
  {
    if (command.equalsIgnoreCase(voiceCommand.phrase))
    {
      matchedCommand = &voiceCommand;
      break;
    }
  }

  if (matchedCommand == nullptr)
    return false;

  const EspNowReceiver *target = findReceiver(matchedCommand->receiverId);
  if (!espNowReady || target == nullptr)
  {
    showMessage("ESP-NOW chua san sang");
    return false;
  }

  ESPNowMessage message = {};
  message.value = matchedCommand->value;
  if (esp_now_send(target->mac,
                   reinterpret_cast<const uint8_t *>(&message),
                   sizeof(message)) != ESP_OK)
  {
    showMessage("Loi gui ESP-NOW", target->id);
    return false;
  }

  // Serial.print("ESP-NOW pump command queued: value=");
  // Serial.println(message.value);
  showMessage("ESP-NOW sent:", command);
  delay(2000);
  return true;
}
