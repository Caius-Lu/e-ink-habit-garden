#ifndef STORE_H
#define STORE_H
#include <EEPROM.h>
#include <string.h>

// Both boards must open the same span. Shorter commits can erase or truncate
// the dashboard record even when only the original settings are being saved.
constexpr size_t STORE_EEPROM_BYTES = 1280;
constexpr int DASH_EEPROM_OFFSET = 512;

inline bool openStore()
{
#ifdef ESP8266
  EEPROM.begin(STORE_EEPROM_BYTES); // This core returns void.
#else
  if (!EEPROM.begin(STORE_EEPROM_BYTES)) return false;
#endif
  if (EEPROM.length() == STORE_EEPROM_BYTES) return true;
  EEPROM.end();
  return false;
}

inline bool commitStore()
{
  const bool ok = EEPROM.commit();
  EEPROM.end();
  return ok;
}

template <size_t N>
inline bool storedStringValid(const char (&text)[N])
{
  return memchr(text, 0, N) != nullptr;
}

const char *storeName = "einktodo.com";

struct Setting
{
  char apiKey[41] = "";
  char apiUrl[200] = "https://www.einktodo.com/api/display";
};

const int settingSavedFlag = 0x1234;

struct RunningValue
{
  char todoLastModified[30] = "";
};
const int runningValueSavedFlag = 0x5678;
static_assert(2 * sizeof(int) + sizeof(Setting) + sizeof(RunningValue) <= DASH_EEPROM_OFFSET,
              "Legacy settings overlap the dashboard");

bool saveSetting(Setting setting)
{
  if (!openStore()) return false;
  EEPROM.put(0, settingSavedFlag);
  EEPROM.put(sizeof(int), setting);
  return commitStore();
}

Setting loadSetting()
{
  Setting setting;
  if (!openStore()) return setting;
  int flag = 0;
  EEPROM.get(0, flag);
  if (flag != settingSavedFlag)
  {
    EEPROM.end();
    return setting;
  }
  EEPROM.get(sizeof(int), setting);
  EEPROM.end();
  if (!storedStringValid(setting.apiKey) || !storedStringValid(setting.apiUrl)) return Setting{};
  return setting;
}

bool removeSetting()
{
  if (!openStore()) return false;
  EEPROM.put(0, 0);
  return commitStore();
}

bool saveRunningValue(RunningValue runningValue)
{
  if (!openStore()) return false;
  EEPROM.put(sizeof(int) + sizeof(Setting), runningValueSavedFlag);
  EEPROM.put(sizeof(int) + sizeof(Setting) + sizeof(int), runningValue);
  return commitStore();
}

RunningValue loadRunningValue()
{
  RunningValue runningValue;
  if (!openStore()) return runningValue;
  int flag = 0;
  EEPROM.get(sizeof(int) + sizeof(Setting), flag);
  if (flag != runningValueSavedFlag)
  {
    EEPROM.end();
    return runningValue;
  }
  EEPROM.get(sizeof(int) + sizeof(Setting) + sizeof(int), runningValue);
  EEPROM.end();
  if (!storedStringValid(runningValue.todoLastModified)) return RunningValue{};
  return runningValue;
}

bool removeRunningValue()
{
  if (!openStore()) return false;
  EEPROM.put(sizeof(int) + sizeof(Setting), 0);
  return commitStore();
}

Setting setting;
RunningValue runningValue;

void initStore()
{
  setting = loadSetting();
  runningValue = loadRunningValue();
}

#endif // STORE_H