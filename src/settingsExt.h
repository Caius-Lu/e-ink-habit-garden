// 仪表盘扩展设置：存 EEPROM 512 偏移之后，独立 magic，不影响原 store.h 的数据
#ifndef _SETTINGS_EXT_H_
#define _SETTINGS_EXT_H_

#include "store.h"

#define DASH_SETTINGS_MAGIC 0xD45C

struct DashSettings
{
  char city[40] = "北京";      // 天气城市名（Open-Meteo geocoding 解析经纬度）
  float lat = 0;
  float lon = 0;
  char githubUser[40] = "";    // GitHub 用户名（留空隐藏该栏）
  char githubToken[64] = "";   // GitHub Token（可选，用于未读通知数）
  char usageLabel[24] = "AI 用量"; // 用量栏标题
  char usageUrl[200] = "";     // 用量接口 URL（返回 JSON，留空隐藏该栏）
  char usageKey[80] = "";      // 用量接口 Bearer Key（可选）
  char usagePath[48] = "percent"; // JSON 数字路径，如 data.percent
  // 不在固件中内置密钥；首次在配网页或 /settings 填写。
  char todoApiKey[48] = ""; // einktodo API Key
  char todoApiUrl[120] = "https://www.einktodo.com/api/display/v2"; // einktodo API URL
};

DashSettings dashSettings;

static_assert(DASH_EEPROM_OFFSET + sizeof(int) + sizeof(DashSettings) <= STORE_EEPROM_BYTES,
              "Dashboard settings exceed EEPROM capacity");

inline bool validDashSettings(const DashSettings &v)
{
  // Legacy firmware could save the magic without room for the payload.
  return storedStringValid(v.city) && storedStringValid(v.githubUser) &&
         storedStringValid(v.githubToken) && storedStringValid(v.usageLabel) &&
         storedStringValid(v.usageUrl) && storedStringValid(v.usageKey) &&
         storedStringValid(v.usagePath) && storedStringValid(v.todoApiKey) &&
         storedStringValid(v.todoApiUrl) &&
         v.lat >= -90 && v.lat <= 90 && v.lon >= -180 && v.lon <= 180;
}

bool saveDashSettingsRecord(const DashSettings &candidate)
{
  if (!validDashSettings(candidate) || !openStore()) return false;
  EEPROM.put(DASH_EEPROM_OFFSET, (int)DASH_SETTINGS_MAGIC);
  EEPROM.put(DASH_EEPROM_OFFSET + sizeof(int), candidate);
  return commitStore();
}

bool saveDashSettings()
{
  return saveDashSettingsRecord(dashSettings);
}

void loadDashSettings()
{
  if (!openStore()) return;
  int magic = 0;
  EEPROM.get(DASH_EEPROM_OFFSET, magic);
  if (magic == DASH_SETTINGS_MAGIC)
  {
    DashSettings candidate;
    EEPROM.get(DASH_EEPROM_OFFSET + sizeof(int), candidate);
    if (validDashSettings(candidate)) dashSettings = candidate;
  }
  EEPROM.end();
}

#endif
