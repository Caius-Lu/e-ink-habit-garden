#ifndef _HABIT_GARDEN_H_
#define _HABIT_GARDEN_H_

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <time.h>
#include "clock.h"
#include "habitLogic.h"
#include "fileCommit.h"

#define HABIT_COUNT 3

struct HabitGarden
{
  char names[HABIT_COUNT][25];
  HabitProgress progress[HABIT_COUNT];
};

HabitGarden garden;
const char *gardenFileName = "/garden.json";

int32_t gardenToday()
{
  time_t now = time(nullptr);
  // Unset clocks can count seconds since boot for more than a day.
  if (now < 1577836800L) // 2020-01-01 UTC
    return 0;
  return (int32_t)((static_cast<int64_t>(now) + TZ_SEC) / 86400);
}

void resetGardenDefaults()
{
  memset(&garden, 0, sizeof(garden));
  strncpy(garden.names[0], "阅读", sizeof(garden.names[0]) - 1);
  strncpy(garden.names[1], "运动", sizeof(garden.names[1]) - 1);
  strncpy(garden.names[2], "早睡", sizeof(garden.names[2]) - 1);
}

bool saveGardenRecord(const HabitGarden &record)
{
  JsonDocument doc;
  JsonArray habits = doc["habits"].to<JsonArray>();
  for (int i = 0; i < HABIT_COUNT; i++)
  {
    JsonObject h = habits.add<JsonObject>();
    h["name"] = record.names[i];
    h["total"] = record.progress[i].total;
    h["streak"] = record.progress[i].streak;
    h["lastDay"] = record.progress[i].lastDay;
  }
  if (doc.overflowed()) return false;
  const size_t expected = measureJson(doc);
  String text;
  if (!expected || !text.reserve(expected)) return false;
  if (serializeJson(doc, text) != expected || text.length() != expected) return false;
  return replaceTextFile(gardenFileName, "/garden.tmp", text);
}

bool saveGarden()
{
  return saveGardenRecord(garden);
}

void loadGarden()
{
  resetGardenDefaults();
  File f = LittleFS.open(gardenFileName, "r");
  if (!f) return;
  JsonDocument doc;
  if (deserializeJson(doc, f))
  {
    f.close();
    return;
  }
  f.close();
  JsonArrayConst habits = doc["habits"].as<JsonArrayConst>();
  for (int i = 0; i < HABIT_COUNT && i < (int)habits.size(); i++)
  {
    const char *name = habits[i]["name"] | "";
    if (name[0]) strlcpy(garden.names[i], name, sizeof(garden.names[i]));
    garden.progress[i].total = habits[i]["total"] | 0;
    garden.progress[i].streak = habits[i]["streak"] | 0;
    garden.progress[i].lastDay = habits[i]["lastDay"] | 0;
  }
}

bool habitDoneToday(int index)
{
  return index >= 0 && index < HABIT_COUNT && doneOnDay(garden.progress[index], gardenToday());
}

enum class CheckInResult { Saved, AlreadyDone, InvalidIndex, ClockUnavailable, StorageFailed };

CheckInResult gardenCheckInResult(int index)
{
  if (index < 0 || index >= HABIT_COUNT) return CheckInResult::InvalidIndex;
  const int32_t today = gardenToday();
  if (today <= 0) return CheckInResult::ClockUnavailable;
  // A known check-in in the future means the device clock moved backwards.
  for (int i = 0; i < HABIT_COUNT; i++)
    if (garden.progress[i].lastDay > today) return CheckInResult::ClockUnavailable;

  HabitGarden next = garden;
  if (!checkInHabit(next.progress[index], today)) return CheckInResult::AlreadyDone;
  if (!saveGardenRecord(next)) return CheckInResult::StorageFailed;
  garden = next;
  return CheckInResult::Saved;
}

bool gardenCheckIn(int index)
{
  return gardenCheckInResult(index) == CheckInResult::Saved;
}

// A storage or clock failure must not silently advance to another habit.
int gardenCheckInNext()
{
  for (int i = 0; i < HABIT_COUNT; i++)
  {
    const CheckInResult result = gardenCheckInResult(i);
    if (result == CheckInResult::Saved) return i;
    if (result != CheckInResult::AlreadyDone) return -2;
  }
  return -1;
}

uint32_t gardenTotal()
{
  uint32_t total = 0;
  for (int i = 0; i < HABIT_COUNT; i++) total += garden.progress[i].total;
  return total;
}

int gardenDoneCount()
{
  int done = 0;
  for (int i = 0; i < HABIT_COUNT; i++) if (habitDoneToday(i)) done++;
  return done;
}

#endif
