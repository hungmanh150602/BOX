#include "Config.h"
#include <ArduinoJson.h>
#include <SD.h>
#include <cstring>

static constexpr char CONFIG_FILE[] = "/config.json";
AppConfig appConfig = {};

const uint8_t SCREEN_WIDTH = 128;
const uint8_t SCREEN_HEIGHT = 64;
const int8_t OLED_RESET = -1;
const uint8_t OLED_ADDRESS = 0x3C;
const uint8_t BUTTON_PIN = 4;
const uint8_t SD_CS_PIN = 5;
const int8_t SPI_MOSI_PIN = 23;
const int8_t SPI_MISO_PIN = 19;
const int8_t SPI_SCK_PIN = 18;

const int8_t I2S_SPEAKER_DOUT = 25;
const int8_t I2S_SPEAKER_BCLK = 27;
const int8_t I2S_SPEAKER_LRC = 26;
const i2s_port_t MIC_I2S_PORT = I2S_NUM_1;
const int8_t MIC_I2S_WS = 15;
const int8_t MIC_I2S_SD = 13;
const int8_t MIC_I2S_SCK = 2;

const uint8_t WAV_HEADER_SIZE = 44;

static bool isNonEmptyString(JsonVariantConst value)
{
  return value.is<const char *>() && value.as<const char *>()[0] != '\0';
}

static int8_t hexDigit(char value)
{
  if (value >= '0' && value <= '9')
  {
    return value - '0';
  }
  if (value >= 'a' && value <= 'f')
  {
    return value - 'a' + 10;
  }
  if (value >= 'A' && value <= 'F')
  {
    return value - 'A' + 10;
  }
  return -1;
}

static bool readUnicastMac(JsonVariantConst value, uint8_t mac[6])
{
  if (value.is<const char *>())
  {
    const char *text = value.as<const char *>();
    if (text == nullptr || std::strlen(text) != 17)
    {
      return false;
    }

    for (size_t i = 0; i < 6; ++i)
    {
      const size_t offset = i * 3;
      const int8_t high = hexDigit(text[offset]);
      const int8_t low = hexDigit(text[offset + 1]);
      if (high < 0 || low < 0 || (i < 5 && text[offset + 2] != ':'))
      {
        return false;
      }
      mac[i] = static_cast<uint8_t>((high << 4) | low);
    }
  }
  else if (value.is<JsonArrayConst>())
  {
    JsonArrayConst values = value.as<JsonArrayConst>();
    if (values.size() != 6)
    {
      return false;
    }

    for (size_t i = 0; i < 6; ++i)
    {
      JsonVariantConst byte = values[i];
      if (!byte.is<uint8_t>())
      {
        return false;
      }
      mac[i] = byte.as<uint8_t>();
    }
  }
  else
  {
    return false;
  }

  bool allZero = true;
  bool allBroadcast = true;
  for (size_t i = 0; i < 6; ++i)
  {
    allZero = allZero && mac[i] == 0;
    allBroadcast = allBroadcast && mac[i] == 0xFF;
  }
  return !allZero && !allBroadcast && (mac[0] & 0x01) == 0;
}

bool loadAppConfig()
{
  File configFile = SD.open(CONFIG_FILE, FILE_READ);
  if (!configFile)
  {
    // Serial.println("Failed to open config file");
    return false;
  }

  JsonDocument document;
  DeserializationError error = deserializeJson(document, configFile);
  configFile.close();
  if (error)
  {
    // Serial.print("Failed to parse config file: ");
    // Serial.println(error.c_str());
    return false;
  }

  AppConfig loaded = {};
  JsonArrayConst profiles = document["wifi"].as<JsonArrayConst>();
  if (profiles.size() == 0 || profiles.size() > WIFI_PROFILE_MAX)
  {
    // Serial.println("Invalid number of WiFi profiles (expected 1-20)");
    return false;
  }

  for (JsonObjectConst profile : profiles)
  {
    JsonVariantConst ssid = profile["ssid"];
    JsonVariantConst password = profile["password"];
    if (!isNonEmptyString(ssid) || !password.is<const char *>())
    {
      // Serial.println("Invalid WiFi profile");
      return false;
    }

    WiFiProfile wifiProfile;
    wifiProfile.ssid = ssid.as<const char *>();
    wifiProfile.password = password.as<const char *>();
    for (const WiFiProfile &existing : loaded.wifiProfiles)
    {
      if (existing.ssid == wifiProfile.ssid)
      {
        // Serial.println("Duplicate WiFi SSID");
        return false;
      }
    }
    loaded.wifiProfiles.push_back(wifiProfile);
  }

  JsonObjectConst deepgram = document["deepgram"].as<JsonObjectConst>();
  JsonObjectConst gemini = document["gemini"].as<JsonObjectConst>();
  JsonObjectConst radio = document["radio"].as<JsonObjectConst>();
  JsonObjectConst timeouts = document["timeouts"].as<JsonObjectConst>();
  JsonVariantConst receiversValue = document["espNowReceivers"];
  JsonVariantConst deepgramApiKey = deepgram["apiKey"];
  JsonVariantConst deepgramUrl = deepgram["url"];
  JsonVariantConst geminiApiKey = gemini["apiKey"];
  JsonVariantConst geminiUrl = gemini["url"];
  JsonVariantConst radioUrl = radio["url"];
  JsonVariantConst recordFile = radio["recordFile"];
  JsonVariantConst musicDirectory = radio["musicDirectory"];
  JsonVariantConst httpTimeout = timeouts["httpMs"];
  JsonVariantConst wifiConnectTimeout = timeouts["wifiConnectMs"];
  JsonVariantConst wifiRetryInterval = timeouts["wifiRetryMs"];
  JsonVariantConst sampleRate = document["sampleRate"];
  const bool hasReceiverList = receiversValue.is<JsonArrayConst>();

  if (!deepgramApiKey.is<const char *>() || !isNonEmptyString(deepgramUrl) ||
      !geminiApiKey.is<const char *>() || !isNonEmptyString(geminiUrl) ||
      !isNonEmptyString(radioUrl) || !isNonEmptyString(recordFile) ||
      !isNonEmptyString(musicDirectory))
  {
    // Serial.println("Invalid or missing API/radio config values");
    return false;
  }

  if (!hasReceiverList)
  {
    // Serial.println("Missing or invalid espNowReceivers list");
    return false;
  }

  if (!httpTimeout.is<uint32_t>() || httpTimeout.as<uint32_t>() == 0 ||
      !wifiConnectTimeout.is<uint32_t>() || wifiConnectTimeout.as<uint32_t>() == 0 ||
      !wifiRetryInterval.is<uint32_t>() || wifiRetryInterval.as<uint32_t>() == 0 ||
      !sampleRate.is<uint32_t>() || sampleRate.as<uint32_t>() == 0)
  {
    // Serial.println("Invalid timeout or sampleRate: values must be positive integers");
    return false;
  }

  JsonArrayConst receivers = receiversValue.as<JsonArrayConst>();
  if (receivers.size() == 0 || receivers.size() > ESP_NOW_MAX_RECEIVERS)
  {
    // Serial.println("Invalid number of ESP-NOW receivers");
    return false;
  }

  for (size_t i = 0; i < receivers.size(); ++i)
  {
    JsonObjectConst entry = receivers[i].as<JsonObjectConst>();
    JsonVariantConst id = entry["id"];
    JsonVariantConst macValue = entry["mac"];
    EspNowReceiver receiver = {};
    if (!isNonEmptyString(id) || !readUnicastMac(macValue, receiver.mac))
    {
      // Serial.println("Invalid ESP-NOW receiver");
      return false;
    }

    receiver.id = id.as<const char *>();
    for (const EspNowReceiver &existing : loaded.espNowReceivers)
    {
      if (existing.id == receiver.id ||
          std::memcmp(existing.mac, receiver.mac, sizeof(receiver.mac)) == 0)
      {
        // Serial.println("Duplicate ESP-NOW receiver");
        return false;
      }
    }
    loaded.espNowReceivers.push_back(receiver);
  }

  loaded.deepgramApiKey = deepgramApiKey.as<const char *>();
  loaded.deepgramUrl = deepgramUrl.as<const char *>();
  loaded.geminiApiKey = geminiApiKey.as<const char *>();
  loaded.geminiUrl = geminiUrl.as<const char *>();
  loaded.radioHost = radioUrl.as<const char *>();
  loaded.recordFile = recordFile.as<const char *>();
  loaded.sdMusicDirectory = musicDirectory.as<const char *>();
  loaded.httpTimeoutMs = httpTimeout.as<uint32_t>();
  loaded.wifiConnectTimeoutMs = wifiConnectTimeout.as<uint32_t>();
  loaded.wifiRetryIntervalMs = wifiRetryInterval.as<uint32_t>();
  loaded.sampleRate = sampleRate.as<uint32_t>();
  appConfig = loaded;
  return true;
}

bool i2s_config(void)
{
  i2s_config_t micConfig = {};
  micConfig.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
  micConfig.sample_rate = appConfig.sampleRate;
  micConfig.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  micConfig.channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
  micConfig.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  micConfig.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  micConfig.dma_buf_count = 8;
  micConfig.dma_buf_len = AUDIO_BUFFER_SIZE / 4;
  micConfig.use_apll = false;
  micConfig.tx_desc_auto_clear = false;
  micConfig.fixed_mclk = 0;

  i2s_pin_config_t micPins = {};
  micPins.bck_io_num = MIC_I2S_SCK;
  micPins.ws_io_num = MIC_I2S_WS;
  micPins.data_out_num = I2S_PIN_NO_CHANGE;
  micPins.data_in_num = MIC_I2S_SD;

  esp_err_t installResult = i2s_driver_install(MIC_I2S_PORT, &micConfig, 0, nullptr);
  if (installResult != ESP_OK)
  {
    return false;
  }

  esp_err_t pinResult = i2s_set_pin(MIC_I2S_PORT, &micPins);
  if (pinResult != ESP_OK)
  {
    i2s_driver_uninstall(MIC_I2S_PORT);
    return false;
  }

  i2s_zero_dma_buffer(MIC_I2S_PORT);
  i2s_start(MIC_I2S_PORT);
  return true;
}
