#ifndef __BUTTON_H__
#define __BUTTON_H__

#include <OneButton.h>
#include "network.h"

// GPIO16 is not an ordinary pull-up input on ESP8266. On WROVER GPIO16/17
// belong to PSRAM. Even constructing OneButton(pin, ...) configures the pin.
#if defined(BUTTON_PIN) && BUTTON_PIN >= 0 && BUTTON_PIN != 16 && !(defined(ESP32) && BUTTON_PIN == 17)
#define GARDEN_BUTTON_ENABLED 1
OneButton button(BUTTON_PIN, true);
#else
#define GARDEN_BUTTON_ENABLED 0
#endif

inline void tickButton()
{
#if GARDEN_BUTTON_ENABLED
  button.tick();
#endif
}

#ifdef DASHBOARD
volatile bool refreshRequested = false;
#endif

// 配网请求：按键/网页/串口都能置位，由主循环安全地启动配网门户
volatile bool portalRequested = false;

void buttonClick()
{
  Serial.println("Button clicked");
#ifdef DASHBOARD
  int checked = gardenCheckInNext();
  if (checked >= 0)
  {
    Serial.printf("Garden check-in: %s\n", garden.names[checked]);
    refreshRequested = true;
  }
  else if (checked == -1)
    Serial.println("Garden: all habits completed today");
  else
    Serial.println("Garden: check-in failed, check clock and storage");
#else
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("force update todo");
    strcpy(runningValue.todoLastModified, "");
    saveRunningValue(runningValue);
    updating = true;
    downloadAndDrawTodo();
    updating = false;
  }
  else
  {
    Serial.println("WiFi not connected");
  }
#endif
}

void buttonDoubleClick()
{
  Serial.println("Button double clicked");
#ifdef DASHBOARD
  refreshRequested = true; // 双击也触发刷新，怎么按都有反馈
#endif
}

void buttonLongPress()
{
  Serial.println("Button long pressed -> request config portal");
  portalRequested = true;
}

void initButton()
{
#if GARDEN_BUTTON_ENABLED
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  delay(5);
  int idle = digitalRead(BUTTON_PIN);
  Serial.printf("Button on GPIO%d, idle level=%d (按下应为0)\n", BUTTON_PIN, idle);
  button.attachClick(buttonClick);
  button.attachDoubleClick(buttonDoubleClick);
  button.attachLongPressStart(buttonLongPress);
#else
  Serial.println("Physical button disabled: verify board wiring before choosing a free GPIO");
#endif
}

#endif
