#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <driver/i2s.h>

/** User configuration: network credentials, API settings, and network timeouts. */
extern const char WIFI_SSID_1[];
extern const char WIFI_PASSWORD_1[];
extern const char WIFI_SSID_2[];
extern const char WIFI_PASSWORD_2[];

extern const struct WiFiProfile WIFI_PROFILES[2];
extern const size_t WIFI_PROFILE_COUNT;

extern const char DEEPGRAM_API_KEY[];
extern const char DEEPGRAM_URL[];

extern const char GEMINI_API_KEY[];
extern const char GEMINI_URL[];
/** Complete Gemini generateContent endpoint URL. */

extern const uint8_t ESP_NOW_RECEIVER_MAC[6];

extern const char HOST_RADIO[];
extern const char RECORD_FILE[];
extern const char SD_MUSIC_DIRECTORY[];

extern const uint32_t HTTP_TIMEOUT_MS;
extern const uint32_t WIFI_CONNECT_TIMEOUT_MS;
extern const uint32_t WIFI_RETRY_INTERVAL_MS;
/** End of user configuration. */

/** Hardware pin map, OLED dimensions, and recording parameters. */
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

extern const uint32_t SAMPLE_RATE;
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

struct WiFiProfile
{
  const char *ssid;
  const char *password;
};

struct Track
{
  String displayName;
  String path;
};

bool i2s_config(void);

#endif