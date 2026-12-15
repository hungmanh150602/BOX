#ifndef WIFI_MANAGER_HPP
#define WIFI_MANAGER_HPP

#include <stddef.h>

extern int selectedWiFi;

bool scanWiFiNetworks();
size_t availableWiFiCount();
String scannedWiFiSSID(size_t availableIndex);
void connectSelectedWiFi();
void maintainWiFiConnection();

#endif // WIFI_MANAGER_HPP