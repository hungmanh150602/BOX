
#include "MenuRender.hpp"
#include "MenuController.hpp"
#include "wifi/WiFiManager.hpp"
#include "music/MusicPlayer.hpp"
#include <WiFi.h>
#include <Wire.h>

Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool oledReady = false;

/**
 * OLED display functions.
 *
 * Menu data is read from global selection variables.
 * appState determines the current screen layout.
 */
void showMessage(const String &line1, const String &line2)
{
  /**
   * Show a short message independently of appState.
   * Skip the operation safely if OLED initialization failed.
   */
  if (!oledReady)
    return;

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 12);
  oled.println(line1);
  if (line2.length())
  {
    oled.setCursor(0, 32);
    oled.println(line2);
  }
  oled.display();
}

void renderMainMenu()
{
  /** Draw two menu items on two rows and mark the selected item with ">". */
  static const char *items[] = {
      "WiFi", "Ghi am", "Phat nhac",
      "Am luong", "WiFi IP", "Chat Bot"};

  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setTextColor(SSD1306_WHITE);

  int firstItem = (selectedMainMenu / 2) * 2;

  for (int row = 0; row < 2; ++row)
  {
    int index = firstItem + row;

    if (index >= 6)
      continue;

    oled.setCursor(0, row == 0 ? 8 : 36);
    oled.print(index == selectedMainMenu ? ">" : " ");
    oled.print(items[index]);
  }
  oled.display();
}

void renderCurrentScreen()
{
  /**
   * Route appState to the matching layout and flush the display buffer
   * to the OLED with oled.display().
   */
  if (!oledReady)
    return;

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);

  switch (appState)
  {
  case AppState::MAIN_MENU:
    renderMainMenu();
    return;

  case AppState::WIFI_MENU:
  {
    size_t networkCount = availableWiFiCount();
    if (networkCount == 0)
    {
      oled.setCursor(0, 24);
      oled.println("Khong tim thay WiFi");
      break;
    }

    size_t firstNetwork = (static_cast<size_t>(selectedWiFi) / 3) * 3;
    for (size_t row = 0; row < 3; ++row)
    {
      size_t networkIndex = firstNetwork + row;
      if (networkIndex >= networkCount)
      {
        break;
      }

      oled.setCursor(0, 5 + row * 21);
      oled.print(selectedWiFi == static_cast<int>(networkIndex) ? "> " : "  ");
      oled.println(scannedWiFiSSID(networkIndex));
    }
    break;
  }

  case AppState::RECORD_MENU:
    oled.setCursor(0, 10);
    oled.println("Giu nut de ghi am");
    oled.setCursor(0, 32);
    oled.println("Nha nut de ket thuc");
    break;

  case AppState::MUSIC_MENU:
    oled.setTextSize(2);
    oled.setCursor(0, 10);
    oled.print(selectedMusicSourceIndex == 0 ? "> " : "  ");
    oled.println("Radio");
    oled.setCursor(0, 35);
    oled.print(selectedMusicSourceIndex == 1 ? "> " : "  ");
    oled.println("The SD");
    break;

  case AppState::TRACK_MENU:
  {
    if (sdTracks.empty())
    {
      oled.setCursor(0, 20);
      oled.println("Khong co nhac SD");
      break;
    }

    int first = (selectedTrack / 3) * 3;

    oled.setCursor(0, 8);
    oled.print(selectedTrack == first ? "> " : "  ");
    oled.println(sdTracks[first].displayName);

    if (first + 1 < static_cast<int>(sdTracks.size()))
    {
      oled.setCursor(0, 29);
      oled.print(selectedTrack == first + 1 ? "> " : "  ");
      oled.println(sdTracks[first + 1].displayName);
    }

    if (first + 2 < static_cast<int>(sdTracks.size()))
    {
      oled.setCursor(0, 50);
      oled.print(selectedTrack == first + 2 ? "> " : "  ");
      oled.println(sdTracks[first + 2].displayName);
    }
    break;
  }

  case AppState::VOLUME_MENU:
    oled.setTextSize(2);
    oled.setCursor(0, 10);
    oled.println("Am luong");
    oled.setCursor(0, 35);
    oled.println(volumeLevel);
    break;

  case AppState::WIFI_INFO:
    oled.setCursor(0, 8);
    oled.println("WiFi IP:");
    oled.setCursor(0, 35);
    oled.println(WiFi.isConnected() ? WiFi.localIP().toString() : "Chua ket noi");
    break;

  case AppState::VOICE_AI_MENU:
    oled.setCursor(0, 10);
    oled.println("Giu nut de hoi AI");
    oled.setCursor(0, 35);
    oled.println("Nha nut de gui");
    break;

  case AppState::PLAYING_RADIO:
  case AppState::PLAYING_SD:
    oled.setCursor(0, 8);
    oled.println(isMusicPaused() ? "Tam dung nhac" : "Dang phat nhac");
    oled.setCursor(0, 29);
    if (appState == AppState::PLAYING_RADIO)
    {
      oled.println("Internet Radio");
    }
    else if (selectedTrack >= 0 &&
             selectedTrack < static_cast<int>(sdTracks.size()))
    {
      oled.println(sdTracks[selectedTrack].displayName);
      if (currentTrackArtist.length() > 0)
      {
        oled.setCursor(0, 50);
        oled.setTextWrap(false);
        oled.print("Tac Gia: ");
        oled.print(currentTrackArtist);
        oled.setTextWrap(true);
      }
    }
    else
    {
      oled.println("Khong co nhac SD");
    }
    break;

  case AppState::RECORDING:
    oled.setCursor(0, 10);
    oled.println("DANG GHI AM...");
    oled.setCursor(0, 32);
    oled.println("Nha nut de ket thuc");
    break;

  case AppState::ERROR:
    oled.setCursor(0, 10);
    oled.println("ERROR");
    break;
  }

  oled.display();
}

void enterState(AppState nextState)
{
  /** Update the application state and redraw the screen immediately. */
  appState = nextState;
  renderCurrentScreen();
}
/** End of OLED display functions. */