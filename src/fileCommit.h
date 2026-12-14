#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <string.h>

// Stage on the same LittleFS volume. Never remove the previous good file:
// a failed write, read-back or rename must leave it available after restart.
inline bool replaceTextFile(const char *path, const char *tmp, const String &text)
{
  const size_t length = text.length();
  File file = LittleFS.open(tmp, "w");
  if (!file) return false;
  bool ok = length == 0 ||
            file.write(reinterpret_cast<const uint8_t *>(text.c_str()), length) == length;
  file.flush();
  ok = ok && file.getWriteError() == 0;
  file.close();

  if (ok)
  {
    File check = LittleFS.open(tmp, "r");
    ok = check && check.size() == length;
    uint8_t buffer[64];
    for (size_t offset = 0; ok && offset < length; offset += sizeof(buffer))
    {
      const size_t remaining = length - offset;
      const size_t count = remaining < sizeof(buffer) ? remaining : sizeof(buffer);
      ok = static_cast<size_t>(check.read(buffer, count)) == count &&
           memcmp(buffer, text.c_str() + offset, count) == 0;
    }
    if (check) check.close();
  }

  if (ok && LittleFS.rename(tmp, path)) return true;
  LittleFS.remove(tmp);
  return false;
}
