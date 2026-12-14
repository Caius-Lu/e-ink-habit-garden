#ifndef _NETWORK_H_
#define _NETWORK_H_

#include <WiFiManager.h>
#include "config.h"
#include "display.h"
#include "store.h"
#include "clock.h"

WiFiManager wifiManager;

WiFiManagerParameter apiKey("apiKey", "API Key", "", sizeof(setting.apiKey) - 1);
WiFiManagerParameter apiUrl("apiUrl", "API URL", "", sizeof(setting.apiUrl) - 1);

void configModeCallback(WiFiManager *myWiFiManager)
{

  strcpy(runningValue.todoLastModified, "");
  saveRunningValue(runningValue);

  initDisplay();
  display.setRotation(0); // 仪表盘版按用户观看方向（原生横屏）绘制门户提示

  displayLogln("Entered config mode");
  displayLogln("Please connect to the AP: " + String(myWiFiManager->getConfigPortalSSID()));
  displayLogln("Config Web Server: http://" + WiFi.softAPIP().toString());

#ifdef E_INK_750
  do
  {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setCursor(0, 0);
    display.println("Entered config mode");
    display.println("Please connect to the AP: " + String(myWiFiManager->getConfigPortalSSID()));
    display.println("Password: " + AP_PASSWORD);
    display.println("Config Web Server: http://" + WiFi.softAPIP().toString());
  } while (display.nextPage());

#else
  display.display(true);
#endif

  display.powerOff();
}

void savePreConfigCallback()
{
  Serial.println("Saving network configuration");
}

void saveConfigCallback()
{
  // Serial output may be archived by the PlatformIO monitor.
  Serial.println("Network configured");
  setClock();
}

void setSaveParamsCallback()
{
  Setting next = setting;
  strlcpy(next.apiKey, apiKey.getValue(), sizeof(next.apiKey));
  strlcpy(next.apiUrl, apiUrl.getValue(), sizeof(next.apiUrl));
  if (!saveSetting(next))
  {
    Serial.println("Unable to save device settings");
    return;
  }
  setting = next;
}

bool initWifiWithManager()
{

  wifiManager.setDebugOutput(false);
  Serial.println("Connecting to WiFi...");
  displayLogln("Connecting to WiFi...");
  Serial.println(WiFi.waitForConnectResult());

  apiKey.setValue(setting.apiKey, sizeof(setting.apiKey) - 1);
  apiUrl.setValue(setting.apiUrl, sizeof(setting.apiUrl) - 1);

  wifiManager.addParameter(&apiKey);
  wifiManager.addParameter(&apiUrl);

  wifiManager.setConfigPortalTimeout(600);
  wifiManager.setConfigPortalBlocking(false);
  wifiManager.setConnectTimeout(30);
  wifiManager.setConnectRetries(3);

  wifiManager.setAPCallback(configModeCallback);
  wifiManager.setPreSaveConfigCallback(savePreConfigCallback);
  wifiManager.setSaveConfigCallback(saveConfigCallback);
  wifiManager.setSaveParamsCallback(setSaveParamsCallback);

  wifiManager.setTitle("E-ink Todo List");

  if (wifiManager.autoConnect(AP_SSID.c_str(), AP_PASSWORD.c_str()))
  {

    Serial.println("Connected to WiFi");
    Serial.println(WiFi.waitForConnectResult());
    displayLogln("IP: " + WiFi.localIP().toString());
    return true;
  }
  return false;
}

#endif
