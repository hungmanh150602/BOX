/**
 * ESP32 Audio Player + Voice Assistant
 *
 * Program architecture:
 * - AppState controls the active screen and application workflow.
 * - Button callbacks only record a ButtonEvent or update a status flag.
 * - loop() consumes events, captures I2S audio, maintains WiFi, and plays media.
 *
 * Hardware:
 * - The 128x64 SSD1306 OLED communicates over I2C.
 * - The SD card communicates over SPI.
 * - The microphone captures 16-bit mono PCM through I2S port I2S_NUM_1.
 * - The speaker is controlled by the Audio library and a standard I2S output.
 *
 * Configuration notes:
 * - Fill in the WiFi information and the Deepgram/Gemini API settings first.
 * - HTTP requests are synchronous and may briefly block loop() while waiting.
 * - Callbacks do not access the SD card or call APIs to keep button handling fast.
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneButton.h>
#include <SPI.h>
#include <SD.h>
#include <Audio.h>

#include "config/Config.h"
#include "menu/MenuRender.hpp"
#include "music/MusicPlayer.hpp"
#include "wifi/WiFiManager.hpp"
#include "wifi/EspNowController.hpp"
#include "voice_assistant/VoiceAssistant.hpp"
#include "record/Recorder.hpp"
#include "menu/MenuController.hpp"

OneButton button(BUTTON_PIN, true);

volatile ButtonEvent pendingButtonEvent = ButtonEvent::NONE;

volatile bool longPressActive = false;
bool micReady = false;
bool sdReady = false;
static bool recordingStartAttempted = false;

/**
 * OneButton callback handlers.
 * These callbacks remain short: they only record an event or long-press flag.
 * Recording, HTTP requests, SD access, and OLED operations run outside callbacks.
 */
static void onSingleClick()
{
  pendingButtonEvent = ButtonEvent::SINGLE_CLICK;
}

static void onDoubleClick()
{
  pendingButtonEvent = ButtonEvent::DOUBLE_CLICK;
}

static void onMultiClick()
{
  pendingButtonEvent = ButtonEvent::MULTI_CLICK;
}

static void onDuringLongPress()
{
  longPressActive = true;
}

static void onLongPressStop()
{
  longPressActive = false;
  pendingButtonEvent = ButtonEvent::LONG_PRESS_STOP;
}
/** End of button callbacks. */

/*
 * Hardware and library initialization.
 * Initialization order: button, I2C/OLED, SPI/SD, speaker/microphone I2S,
 * WiFi, button callbacks, and the initial menu screen.
 */
void setup()
{
  /*
   * Configure each peripheral independently.
   * Unavailable devices remain represented by oledReady, sdReady, or micReady
   * so the rest of the application can continue safely.
   */
  // Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Wire.begin();
  oledReady = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!oledReady)
  {
    for (;;)
      ; /* Don't proceed, loop forever */
  }

  oled.display();
  delay(2000); /* Pause for 2 seconds */
  oled.setTextColor(SSD1306_WHITE);

  pinMode(SD_CS_PIN, OUTPUT);
  digitalWrite(SD_CS_PIN, HIGH);
  SPI.begin(SPI_SCK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN);
  sdReady = SD.begin(SD_CS_PIN);

  audio.setPinout(I2S_SPEAKER_BCLK, I2S_SPEAKER_LRC, I2S_SPEAKER_DOUT);
  audio.setVolume(volumeLevel);

  micReady = i2s_config();

  WiFi.mode(WIFI_STA);
  initializeEspNow();

  button.attachClick(onSingleClick);
  button.attachDoubleClick(onDoubleClick);
  button.attachMultiClick(onMultiClick);
  button.attachDuringLongPress(onDuringLongPress);
  button.attachLongPressStop(onLongPressStop);

  if (!sdReady)
  {
    showMessage("SD ERROR", "Kiem tra the SD");
    delay(2000);
  }
  else if (!micReady)
  {
    showMessage("MIC I2S ERROR");
    delay(2000);
  }

  enterState(AppState::MAIN_MENU);
}
/* End of setup(). */

/*
 * Arduino main loop.
 *
 * Each cycle services Audio, polls the button, consumes pending events,
 * captures I2S data, maintains WiFi, advances tracks, and yields briefly.
 */
void loop()
{
  /* Keep the Audio decoder running by calling it every loop cycle. */
  audio.loop();

  /* Poll the physical button through OneButton to generate callbacks/events. */
  button.tick();

  ButtonEvent event = pendingButtonEvent;
  if (event != ButtonEvent::NONE)
  {
    /** Clear the pending event before processing to prevent repeat execution. */
    pendingButtonEvent = ButtonEvent::NONE;
    processButtonEvent(event);
  }

  /*
   * When a long press is detected in recording or voice-assistant mode,
   * start the matching recording workflow. recordingStartAttempted prevents repeats.
   */
  if (longPressActive && !recordingStartAttempted &&
      appState == AppState::RECORD_MENU)
  {
    recordingStartAttempted = true;
    startRecording(RecordingPurpose::TRANSCRIPTION);
  }
  else if (longPressActive && !recordingStartAttempted &&
           appState == AppState::VOICE_AI_MENU)
  {
    recordingStartAttempted = true;
    startRecording(RecordingPurpose::VOICE_ASSISTANT);
  }

  if (!longPressActive && appState != AppState::RECORDING)
  {
    recordingStartAttempted = false;
  }

  processRecording();
  maintainWiFiConnection();
  handleAutoNextTrack();

  delay(1);
}
