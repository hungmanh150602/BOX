
#include <Arduino.h>
#include <Audio.h>
#include "config/Config.h"
#include "wifi/WiFiManager.hpp"
#include "music/MusicPlayer.hpp"
#include "record/Recorder.hpp"
#include "menu/MenuRender.hpp"

AppState appState = AppState::MAIN_MENU;
static bool navigationForward = true;
int selectedMainMenu = 0;

/**
 * Application navigation and action handling.
 *
 * - A single click changes the selection according to navigationForward.
 * - A double click selects the current menu item or performs its action.
 * - A multi click goes back to the previous screen.
 * - Releasing a long press stops recording or reverses navigation direction.
 */
static void moveSelection(int direction)
{
  /** Move the cursor in the active menu; all lists wrap around. */
  switch (appState)
  {
  case AppState::MAIN_MENU:
    selectedMainMenu += direction;
    if (selectedMainMenu < 0)
      selectedMainMenu = 5;
    if (selectedMainMenu > 5)
      selectedMainMenu = 0;
    break;

  case AppState::WIFI_MENU:
    if (availableWiFiCount() == 0)
      break;

    selectedWiFi += direction;
    if (selectedWiFi < 0)
      selectedWiFi = static_cast<int>(availableWiFiCount()) - 1;
    if (selectedWiFi >= static_cast<int>(availableWiFiCount()))
      selectedWiFi = 0;
    break;

  case AppState::MUSIC_MENU:
    selectedMusicSourceIndex += direction;
    if (selectedMusicSourceIndex < 0)
      selectedMusicSourceIndex = 1;
    if (selectedMusicSourceIndex > 1)
      selectedMusicSourceIndex = 0;
    break;

  case AppState::TRACK_MENU:
    if (sdTracks.empty())
      break;

    selectedTrack += direction;
    if (selectedTrack < 0)
      selectedTrack = static_cast<int>(sdTracks.size()) - 1;
    if (selectedTrack >= static_cast<int>(sdTracks.size()))
      selectedTrack = 0;
    break;

  case AppState::VOLUME_MENU:
  case AppState::PLAYING_SD:
    if (resumeMusic())
      break;
    volumeLevel += direction;
    volumeLevel = constrain(volumeLevel, 5, 20);
    audio.setVolume(volumeLevel);
    break;

  case AppState::PLAYING_RADIO:
    resumeMusic();
    break;

  default:
    break;
  }

  renderCurrentScreen();
}

static void processDoubleClick(int direction)
{
  /** Execute the action for the selected menu item or active state. */
  switch (appState)
  {
  case AppState::MAIN_MENU:
    switch (selectedMainMenu)
    {
    case 0:
    {
      bool scanSucceeded = scanWiFiNetworks();
      enterState(AppState::WIFI_MENU);
      if (!scanSucceeded)
      {
        showMessage("Loi quet WiFi");
      }
      break;
    }
    case 1:
      enterState(AppState::RECORD_MENU);
      break;
    case 2:
      enterState(AppState::MUSIC_MENU);
      break;
    case 3:
      enterState(AppState::VOLUME_MENU);
      break;
    case 4:
      enterState(AppState::WIFI_INFO);
      break;
    case 5:
      enterState(AppState::VOICE_AI_MENU);
      break;
    }
    break;

  case AppState::WIFI_MENU:
    connectSelectedWiFi();
    break;

  case AppState::MUSIC_MENU:
    if (selectedMusicSourceIndex == 0)
    {
      startRadio();
    }
    else
    {
      openSDListMenu();
    }
    break;

  case AppState::TRACK_MENU:
    startSDTrack();
    break;

  case AppState::RECORD_MENU:
    showMessage("Giu nut de ghi am");
    break;

  case AppState::VOICE_AI_MENU:
    showMessage("Giu nut de hoi AI");
    break;

  case AppState::VOLUME_MENU:
  case AppState::WIFI_INFO:
    break;

  case AppState::PLAYING_RADIO:
    /** Double-clicking radio playback opens the source-selection menu. */
    stopMusic();
    enterState(AppState::MUSIC_MENU);
    break;

  case AppState::PLAYING_SD:
    /** Double-clicking an SD track stops it and selects the next track. */
    stopMusic();
    selectedTrack += direction;
    if (selectedTrack < 0)
      selectedTrack = static_cast<int>(sdTracks.size()) - 1;
    if (selectedTrack >= static_cast<int>(sdTracks.size()))
      selectedTrack = 0;
    startSDTrack();
    break;

  default:
    break;
  }
}

static void goBack()
{
  /** Pause active music on the first Back; stop and leave on the next. */
  switch (appState)
  {
  case AppState::MAIN_MENU:
    return;

  case AppState::PLAYING_RADIO:
    if (pauseMusic())
    {
      renderCurrentScreen();
      break;
    }
    stopMusic();
    enterState(AppState::MUSIC_MENU);
    break;
  case AppState::PLAYING_SD:
    if (pauseMusic())
    {
      renderCurrentScreen();
      break;
    }
    stopMusic();
    enterState(AppState::TRACK_MENU);
    break;

  case AppState::RECORDING:
    stopRecording();
    break;

  case AppState::PROCESSING_VOICE:
    break;

  case AppState::TRACK_MENU:
    enterState(AppState::MUSIC_MENU);
    break;

  default:
    enterState(AppState::MAIN_MENU);
    break;
  }
}

void processButtonEvent(ButtonEvent event)
{
  /**
   * Consume one ButtonEvent posted by a callback.
   * All application work executes in loop(), never inside the callback.
   */
  if (event == ButtonEvent::NONE)
    return;

  switch (event)
  {
  case ButtonEvent::SINGLE_CLICK:
    moveSelection(navigationForward ? 1 : -1);
    break;

  case ButtonEvent::DOUBLE_CLICK:
    processDoubleClick(navigationForward ? 1 : -1);
    break;

  case ButtonEvent::MULTI_CLICK:
    goBack();
    break;

  case ButtonEvent::LONG_PRESS_START:
    /* Recording starts in loop() to keep callbacks short and responsive. */
    break;

  case ButtonEvent::LONG_PRESS_STOP:
    if (appState == AppState::RECORDING)
    {
      stopRecording();
    }
    else
    {
      navigationForward = !navigationForward;
    }
    break;

  case ButtonEvent::NONE:
    break;
  }
}
/* End of application event handling. */