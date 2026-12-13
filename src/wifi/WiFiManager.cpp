
#include "config/Config.h"
#include "menu/MenuRender.hpp"
#include <WiFi.h>

static uint32_t wifiAttemptStartedAt = 0;
static uint32_t wifiLastRetryAt = 0;
static uint32_t wifiSuccessMessageStartedAt = 0;
static bool wifiConnecting = false;
static bool wifiConnectedBefore = false;
static bool wifiSuccessMessageVisible = false;
int selectedWiFi = 0;

/**
 * WiFi connection manager.
 *
 * connectSelectedWiFi() starts a new connection attempt.
 * maintainWiFiConnection() handles timeout and reconnect behavior after
 * an earlier successful connection.
 */
void connectSelectedWiFi()
{
  /**
   * Validate the profile index, disconnect the old network, switch ESP32 to STA,
   * start the asynchronous connection, and record the timeout start time.
   */
  if (selectedWiFi < 0 || selectedWiFi >= static_cast<int>(WIFI_PROFILE_COUNT))
  {
    return;
  }

  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_PROFILES[selectedWiFi].ssid,
             WIFI_PROFILES[selectedWiFi].password);

  wifiConnecting = true;
  wifiAttemptStartedAt = millis();
  showMessage("Dang ket noi WiFi", WIFI_PROFILES[selectedWiFi].ssid);
}

void maintainWiFiConnection()
{
  /**
   * If connected: clear the connecting flag and show the IP address briefly.
   * If connecting: check the 15-second timeout.
   * If disconnected after prior success: retry reconnect periodically.
   */
  if (wifiSuccessMessageVisible)
  {
    if (millis() - wifiSuccessMessageStartedAt < 2000)
    {
      return;
    }

    wifiSuccessMessageVisible = false;
    renderCurrentScreen();
  }

  if (WiFi.status() == WL_CONNECTED)
  {
    if (wifiConnecting)
    {
      wifiConnecting = false;
      wifiConnectedBefore = true;
      showMessage("Da ket noi WiFi", WiFi.localIP().toString());
      wifiSuccessMessageStartedAt = millis();
      wifiSuccessMessageVisible = true;
    }
    wifiConnectedBefore = true;
    return;
  }

  if (wifiConnecting)
  {
    if (millis() - wifiAttemptStartedAt >= WIFI_CONNECT_TIMEOUT_MS)
    {
      wifiConnecting = false;
      WiFi.disconnect();
      showMessage("Ket noi that bai", "Thu lai trong menu");
      enterState(AppState::WIFI_MENU);
    }
    return;
  }

  /** Attempt automatic recovery after a timeout when WiFi was previously connected. */
  if (wifiConnectedBefore &&
      millis() - wifiLastRetryAt >= WIFI_RETRY_INTERVAL_MS)
  {
    wifiLastRetryAt = millis();
    WiFi.reconnect();
  }
}
/** End of the WiFi manager. */