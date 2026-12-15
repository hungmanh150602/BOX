
#include "config/Config.h"
#include "menu/MenuRender.hpp"
#include <WiFi.h>
#include <vector>

static uint32_t wifiAttemptStartedAt = 0;
static uint32_t wifiLastRetryAt = 0;
static uint32_t wifiSuccessMessageStartedAt = 0;
static bool wifiConnecting = false;
static bool wifiConnectedBefore = false;
static bool wifiSuccessMessageVisible = false;
static std::vector<String> scannedWiFiNetworks;
int selectedWiFi = 0;

bool scanWiFiNetworks()
{
  scannedWiFiNetworks.clear();
  selectedWiFi = 0;
  showMessage("Dang quet WiFi...");

  int networkCount = WiFi.scanNetworks();
  if (networkCount < 0)
  {
    // Serial.printf("WiFi scan failed: %d\n", networkCount);
    WiFi.scanDelete();
    return false;
  }

  for (int networkIndex = 0; networkIndex < networkCount; ++networkIndex)
  {
    String ssid = WiFi.SSID(networkIndex);
    if (ssid.isEmpty())
    {
      continue;
    }

    bool alreadyListed = false;
    for (const String &listedSSID : scannedWiFiNetworks)
    {
      if (listedSSID == ssid)
      {
        alreadyListed = true;
        break;
      }
    }

    if (!alreadyListed)
    {
      scannedWiFiNetworks.push_back(ssid);
    }
  }

  WiFi.scanDelete();
  return true;
}

size_t availableWiFiCount()
{
  return scannedWiFiNetworks.size();
}

String scannedWiFiSSID(size_t availableIndex)
{
  if (availableIndex >= scannedWiFiNetworks.size())
  {
    return "";
  }
  return scannedWiFiNetworks[availableIndex];
}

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
  if (selectedWiFi < 0 ||
      selectedWiFi >= static_cast<int>(scannedWiFiNetworks.size()))
  {
    return;
  }

  const String &selectedSSID = scannedWiFiNetworks[selectedWiFi];
  const WiFiProfile *profile = nullptr;
  for (const WiFiProfile &candidate : appConfig.wifiProfiles)
  {
    if (candidate.ssid == selectedSSID)
    {
      profile = &candidate;
      break;
    }
  }

  if (profile == nullptr)
  {
    return;
  }

  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(profile->ssid.c_str(), profile->password.c_str());

  wifiConnecting = true;
  wifiAttemptStartedAt = millis();
  showMessage("Dang ket noi WiFi", profile->ssid);
}

void maintainWiFiConnection()
{
  /**
   * If connected: clear the connecting flag and show the IP address briefly.
   * If connecting: check the configured timeout.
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
    if (millis() - wifiAttemptStartedAt >= appConfig.wifiConnectTimeoutMs)
    {
      wifiConnecting = false;
      WiFi.disconnect();
      renderCurrentScreen();
    }
    return;
  }

  /** Attempt automatic recovery after a timeout when WiFi was previously connected. */
  if (wifiConnectedBefore &&
      millis() - wifiLastRetryAt >= appConfig.wifiRetryIntervalMs)
  {
    wifiLastRetryAt = millis();
    WiFi.reconnect();
  }
}
/** End of the WiFi manager. */