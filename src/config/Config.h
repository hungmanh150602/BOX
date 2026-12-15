#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <driver/i2s.h>
#include <vector>

static constexpr size_t WIFI_PROFILE_MAX = 20;
static constexpr size_t ESP_NOW_MAX_RECEIVERS = 20;

struct WiFiProfile
{
  String ssid;
  String password;
};

struct EspNowReceiver
{
  String id;
  uint8_t mac[6];
};

struct AppConfig
{
  std::vector<WiFiProfile> wifiProfiles;
  String deepgramApiKey;
  String deepgramUrl;
  String geminiApiKey;
  String geminiUrl;
  std::vector<EspNowReceiver> espNowReceivers;
  String radioHost;
  String recordFile;
  String sdMusicDirectory;
  uint32_t httpTimeoutMs;
  uint32_t wifiConnectTimeoutMs;
  uint32_t wifiRetryIntervalMs;
  uint32_t sampleRate;
};

extern AppConfig appConfig;
bool loadAppConfig();

/** Hardware pin map and OLED dimensions required during startup. */
extern const uint8_t SCREEN_WIDTH;
extern const uint8_t SCREEN_HEIGHT;
extern const int8_t OLED_RESET;
extern const uint8_t OLED_ADDRESS;

extern const uint8_t BUTTON_PIN;

extern const uint8_t SD_CS_PIN;
extern const int8_t SPI_MOSI_PIN;
extern const int8_t SPI_MISO_PIN;
extern const int8_t SPI_SCK_PIN;
extern bool sdReady;

extern const int8_t I2S_SPEAKER_DOUT;
extern const int8_t I2S_SPEAKER_BCLK;
extern const int8_t I2S_SPEAKER_LRC;

extern const i2s_port_t MIC_I2S_PORT;
extern const int8_t MIC_I2S_WS;
extern const int8_t MIC_I2S_SD;
extern const int8_t MIC_I2S_SCK;
extern bool micReady;

enum { AUDIO_BUFFER_SIZE = 512 };
extern const uint8_t WAV_HEADER_SIZE;
/** End of hardware configuration. */

/**
 * Enum types describe:
 * - The active screen/application workflow.
 * - The media source.
 * - The button event type.
 * - The purpose of a recording session.
 */
enum class AppState : uint8_t
{
  MAIN_MENU,
  WIFI_MENU,
  RECORD_MENU,
  MUSIC_MENU,
  TRACK_MENU,
  VOLUME_MENU,
  WIFI_INFO,
  VOICE_AI_MENU,
  PLAYING_RADIO,
  PLAYING_SD,
  RECORDING,
  PROCESSING_VOICE,
  ERROR
};

enum class MusicSource : uint8_t
{
  RADIO,
  SD_CARD
};

enum class ButtonEvent : uint8_t
{
  NONE,
  SINGLE_CLICK,
  DOUBLE_CLICK,
  MULTI_CLICK,
  LONG_PRESS_START,
  LONG_PRESS_STOP
};

enum class RecordingPurpose : uint8_t
{
  NONE,
  TRANSCRIPTION,
  VOICE_ASSISTANT
};

struct Track
{
  String displayName;
  String path;
};

bool i2s_config(void);

#endif