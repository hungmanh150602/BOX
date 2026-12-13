#include "Config.h"

const char WIFI_SSID_1[] = "Manh Hung";
const char WIFI_PASSWORD_1[] = "";
const char WIFI_SSID_2[] = "Thế giới bao la.";
const char WIFI_PASSWORD_2[] = "";

const char DEEPGRAM_API_KEY[] = "";
const char DEEPGRAM_URL[] = "https://api.deepgram.com/v1/listen?language=vi&model=nova-2";
const char GEMINI_API_KEY[] = "";
const char GEMINI_URL[] = "https://generativelanguage.googleapis.com/v1beta/models/gemini-3.5-flash-lite:generateContent";

// Set this to the receiver ESP32's station MAC address before using ESP-NOW.
const uint8_t ESP_NOW_RECEIVER_MAC[6] = {0x50, 0x02, 0x91, 0x76, 0x38, 0x58};

const char HOST_RADIO[] = "http://0n-80s.radionetz.de:8000/0n-70s.mp3";
const char RECORD_FILE[] = "/record.wav";
const char SD_MUSIC_DIRECTORY[] = "/";

const uint32_t HTTP_TIMEOUT_MS = 20000;
const uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
const uint32_t WIFI_RETRY_INTERVAL_MS = 10000;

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

const uint32_t SAMPLE_RATE = 16000;
const uint8_t WAV_HEADER_SIZE = 44;

const WiFiProfile WIFI_PROFILES[2] = {
    {WIFI_SSID_1, WIFI_PASSWORD_1},
    {WIFI_SSID_2, WIFI_PASSWORD_2}};
const size_t WIFI_PROFILE_COUNT =
    sizeof(WIFI_PROFILES) / sizeof(WIFI_PROFILES[0]);

bool i2s_config(void)
{
  i2s_config_t micConfig = {};
  micConfig.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
  micConfig.sample_rate = SAMPLE_RATE;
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
