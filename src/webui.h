// 常驻 Web 管理页（连上 WiFi 后手机浏览器访问设备 IP）
// / 状态与立即刷新  /settings 城市/GitHub/用量配置  /quotes 名言编辑
#ifndef _WEBUI_H_
#define _WEBUI_H_

#ifdef ESP8266
#include <ESP8266WebServer.h>
#define WEB_SERVER_CLASS ESP8266WebServer
#else
#include <WebServer.h>
#define WEB_SERVER_CLASS WebServer
#endif
#include "network.h"
#include "todoList.h"
#include "settingsExt.h"
#include "quotes.h"
#include "weather.h"
#include "github.h"
#include "aiUsage.h"
#include "habitGarden.h"
#include <ArduinoJson.h>

extern volatile bool refreshRequested;
extern volatile bool portalRequested;

WEB_SERVER_CLASS server(80);
bool webUiRunning = false;

String htmlEscape(const String &s)
{
  String r = "";
  for (unsigned int i = 0; i < s.length(); i++)
  {
    char c = s[i];
    if (c == '&') r += "&amp;";
    else if (c == '<') r += "&lt;";
    else if (c == '>') r += "&gt;";
    else if (c == '"') r += "&quot;";
    else if (c == '\'') r += "&#39;"; // Attributes use single quotes.
    else r += c;
  }
  return r;
}

// 注意：ESP8266 上 PROGMEM 不能被 String()/直接解引用安全读取（会触发非对齐访问异常），
// 网页模板放 RAM（约 5KB），避免崩溃
const char HTML_HEAD[] =
    "<!DOCTYPE html><html lang='zh-CN'><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>墨水盆景</title><style>"
    ":root{--ink:#26352d;--paper:#f2eddf;--leaf:#547257;--sun:#d4774d}"
    "body{font-family:Georgia,'Noto Serif SC','Songti SC',serif;max-width:680px;margin:24px auto;"
    "padding:0 16px;color:var(--ink);background:var(--paper);overflow-wrap:anywhere}"
    "h1{font-size:28px;letter-spacing:2px;margin-bottom:4px}h2{font-size:17px;margin:24px 0 9px}"
    ".sub{color:#55665a;margin:0 0 20px}.garden{padding:20px;background:#fffdf5;border:1px solid #c9c2ae;"
    "border-radius:18px;box-shadow:5px 5px 0 #d9d0bc}.habit{display:flex;align-items:center;gap:12px;"
    "padding:12px 0;border-bottom:1px dashed #d8d0bd}.habit:last-child{border:0}.habit b{flex:1;min-width:0}.habit form,.habit .done{flex:none}"
    "@media(max-width:480px){.habit{display:grid;grid-template-columns:auto 1fr auto;gap:4px 10px}"
    ".habit span:nth-child(3){grid-column:2;font-size:14px}.habit form,.habit .done{grid-area:1/3/3/4}}"
    "table{border-collapse:collapse;width:100%;background:#fffdf5;border-radius:8px}"
    "td{padding:8px 10px;border-bottom:1px solid #eee;font-size:14px}"
    "td:first-child{color:#536051;width:38%}"
    "input[type=text],input[type=password],textarea{width:100%;box-sizing:border-box;"
    "padding:9px;font-size:16px;border:1px solid #898c80;border-radius:6px;margin:4px 0 12px}"
    "button{background:var(--leaf);color:#fff;border:0;border-radius:999px;padding:10px 20px;font-size:15px;min-height:44px;cursor:pointer}"
    "a.btn{display:inline-block;margin:6px 8px 6px 0;padding:9px 16px;background:#fff;color:#222;"
    "border-radius:6px;text-decoration:none;font-size:14px;border:1px solid #ddd}"
    ".hint{color:#55665a;font-size:14px;margin:4px 0 12px}label{display:block}"
    ".banner{background:#e8f5e9;border:1px solid #a5d6a7;padding:8px 12px;border-radius:6px;"
    "margin-bottom:12px;font-size:14px}"
    ".done{color:var(--leaf)}.error{background:#fff6ec;color:#822e16;border-color:#be7958}</style></head><body>"
    "<h1>墨水盆景</h1><p class='sub'>把认真生活的日子，养成一株看得见的植物。</p>";
const char HTML_FOOT[] = "</body></html>";

String minutesAgo(unsigned long fetchedAt)
{
  if (fetchedAt == 0)
    return "从未";
  unsigned long s = (millis() - fetchedAt) / 1000;
  if (s < 90)
    return "刚刚";
  return String(s / 60) + " 分钟前";
}

void handleRoot()
{
  String ip = WiFi.localIP().toString();
  unsigned long up = millis() / 1000;
  String page = String(HTML_HEAD);
  if (server.hasArg("check"))
  {
    const String code = server.arg("check");
    if (code == "clock") page += "<div role='alert' class='banner error'>设备时间还不正确。请联网校时后再浇水。</div>";
    else if (code == "store") page += "<div role='alert' class='banner error'>打卡未保存，请检查设备存储后重试。</div>";
    else if (code == "invalid") page += "<div role='alert' class='banner error'>未找到这项日课，请重新选择。</div>";
    else if (code == "done") page += "<div role='status' class='banner'>这项日课今天已经完成。</div>";
  }
  page += "<div class='garden'><h2>今日浇水 · " + String(gardenDoneCount()) + "/" + String(HABIT_COUNT) + "</h2>";
  for (int i = 0; i < HABIT_COUNT; i++)
  {
    bool done = habitDoneToday(i);
    page += "<div class='habit'><span aria-hidden='true'>" + String(done ? "●" : "○") + "</span><b>" + htmlEscape(garden.names[i]) + "</b>";
    page += "<span>连续 " + String(garden.progress[i].streak) + " 天</span>";
    if (!done) page += "<form method='post' action='/checkin'><input type='hidden' name='habit' value='" + String(i) + "'><button aria-label='浇水：" + htmlEscape(garden.names[i]) + "'>浇水</button></form>";
    else page += "<span class='done'>今天已完成</span>";
    page += "</div>";
  }
  page += "</div><h2>设备状态</h2><table>";
  page += "<tr><td>设备地址</td><td>http://" + ip + "</td></tr>";
  page += "<tr><td>WiFi</td><td>" + htmlEscape(WiFi.SSID()) + " (" + String(WiFi.RSSI()) + " dBm)</td></tr>";
  page += "<tr><td>运行时间</td><td>" + String(up / 3600) + " 时 " + String((up % 3600) / 60) + " 分</td></tr>";
  page += "<tr><td>空闲内存</td><td>" + String(ESP.getFreeHeap() / 1024) + " KB</td></tr>";
  page += "<tr><td>天气</td><td>" + (weather.ok ? String("正常 · ") + minutesAgo(weather.fetchedAt) : "未配置或失败") + "</td></tr>";
  page += "<tr><td>成长值</td><td>" + String(gardenTotal()) + " 滴水 · 阶段 " + String(plantStage(gardenTotal()) + 1) + "/6</td></tr>";
  page += "<tr><td>名言</td><td>共 " + String(countQuotes()) + " 条</td></tr>";
  page += "</table><p>";
  page += "<form method='post' action='/refresh'><button>立即刷新屏幕</button></form>";
  page += "<form method='post' action='/portal' style='margin-top:8px'><button style='background:#c0392b'>更换 Wi-Fi（进入配网模式）</button></form>";
  page += "<p><a class='btn' href='/settings'>盆景设置</a><a class='btn' href='/quotes'>名言管理</a>";
  page += "<p class='hint'>刷新墨水屏约需 25 秒，请勿断电。仅在可信局域网内使用本页。</p>";
  page += HTML_FOOT;
  server.send(200, "text/html", page);
}

// String::toInt() silently maps missing or non-numeric form data to habit 0.
CheckInResult checkInFromForm()
{
  const String value = server.arg("habit");
  for (int i = 0; i < HABIT_COUNT; ++i)
    if (value == String(i)) return gardenCheckInResult(i);
  return CheckInResult::InvalidIndex;
}

void handleCheckin()
{
  const char *location = "/";
  switch (checkInFromForm())
  {
    case CheckInResult::Saved: refreshRequested = true; break;
    case CheckInResult::AlreadyDone: location = "/?check=done"; break;
    case CheckInResult::ClockUnavailable: location = "/?check=clock"; break;
    case CheckInResult::StorageFailed: location = "/?check=store"; break;
    default: location = "/?check=invalid"; break;
  }
  server.sendHeader("Location", location);
  server.send(303);
}

void handleApiStatus()
{
  JsonDocument doc;
  doc["name"] = "墨水盆景";
  doc["done"] = gardenDoneCount();
  doc["total"] = gardenTotal();
  doc["stage"] = plantStage(gardenTotal()) + 1;
  doc["ip"] = WiFi.localIP().toString();
  JsonArray habits = doc["habits"].to<JsonArray>();
  for (int i = 0; i < HABIT_COUNT; i++)
  {
    JsonObject h = habits.add<JsonObject>();
    h["index"] = i;
    h["name"] = garden.names[i];
    h["done"] = habitDoneToday(i);
    h["streak"] = garden.progress[i].streak;
    h["total"] = garden.progress[i].total;
  }
  String json;
  serializeJson(doc, json);
  server.send(200, "application/json; charset=utf-8", json);
}

void handleApiCheckin()
{
  int status = 400;
  switch (checkInFromForm())
  {
    case CheckInResult::Saved: refreshRequested = true; status = 200; break;
    case CheckInResult::AlreadyDone: status = 409; break;
    case CheckInResult::ClockUnavailable: status = 503; break;
    case CheckInResult::StorageFailed: status = 500; break;
    default: break;
  }
  server.send(status, "application/json", status == 200 ? "{\"ok\":true}" : "{\"ok\":false}");
}

void handleApiQuotes()
{
  if (server.method() == HTTP_POST)
  {
    if (!saveQuotesText(server.arg("plain")))
    {
      server.send(500, "text/plain", "save failed");
      return;
    }
    refreshRequested = true;
    server.send(200, "application/json", "{\"ok\":true}");
    return;
  }
  server.send(200, "text/plain; charset=utf-8", loadQuotesText());
}

void handleRefresh()
{
  refreshRequested = true;
  server.sendHeader("Location", "/");
  server.send(303);
}

void handlePortal()
{
  portalRequested = true;
  server.sendHeader("Location", "/");
  String page = String(HTML_HEAD);
  page += "<div class='banner' role='status'>已请求进入配网模式。请按墨水屏上的提示连接设备热点并完成配网。</div>";
  page += HTML_FOOT;
  server.send(200, "text/html", page); // 303 后浏览器一般不再展示 body，直接再给一页提示
}

// Validate UTF-8 byte length instead of silently cutting a character in half.
// Omitted fields are unchanged; an explicitly empty secret still clears it.
template <size_t N>
bool readSetting(const String &key, char (&field)[N], bool secret = false, bool keepEmpty = false)
{
  if (!server.hasArg(key)) return true;
  String value = server.arg(key);
  value.trim();
  if ((secret && value == "(不变)") || (keepEmpty && value.length() == 0)) return true;
  if (value.length() >= N) return false;
  strlcpy(field, value.c_str(), N);
  return true;
}

void settingsError(int code, const char *message)
{
  String page = String(HTML_HEAD);
  page += "<div class='banner error' role='alert'>";
  page += message;
  page += "</div><a class='btn' href='/settings'>重新查看设置</a>";
  page += HTML_FOOT;
  server.send(code, "text/html", page);
}

void handleSettings()
{
  if (server.method() == HTTP_POST)
  {
    HabitGarden next = garden;
    for (int i = 0; i < HABIT_COUNT; i++)
      if (!readSetting("habit" + String(i), next.names[i], false, true))
        return settingsError(400, "日课名称太长，请返回修改。每项最多 8 个汉字。");

    DashSettings candidate = dashSettings;
    if (!readSetting("city", candidate.city) ||
        !readSetting("githubUser", candidate.githubUser) ||
        !readSetting("githubToken", candidate.githubToken, true) ||
        !readSetting("usageLabel", candidate.usageLabel) ||
        !readSetting("usageUrl", candidate.usageUrl) ||
        !readSetting("usageKey", candidate.usageKey, true) ||
        !readSetting("usagePath", candidate.usagePath) ||
        !readSetting("todoApiKey", candidate.todoApiKey, true) ||
        !readSetting("todoApiUrl", candidate.todoApiUrl))
      return settingsError(400, "有设置项超过设备容量，未保存。请返回缩短后重试。");

    // Commit the two independent stores in order. Never claim an atomic save.
    bool namesChanged = memcmp(garden.names, next.names, sizeof(garden.names)) != 0;
    if (namesChanged)
    {
      if (!saveGardenRecord(next))
        return settingsError(500, "日课未保存，其他设置未改动。请检查设备存储后重试。");
      garden = next;
    }
    // fetchWeather resolves new coordinates on its next run.
    if (strcmp(candidate.city, dashSettings.city) != 0)
      candidate.lat = candidate.lon = 0;
    if (!saveDashSettingsRecord(candidate))
    {
      return settingsError(500, namesChanged ? "日课名称已保存，其他设置保存失败。请检查设备存储后重试。"
                                               : "设置保存失败。请检查设备存储后重试。");
    }
    dashSettings = candidate;
    server.sendHeader("Location", "/settings?saved=1");
    server.send(303);
    return;
  }

  String page = String(HTML_HEAD);
  if (server.hasArg("saved"))
    page += "<div class='banner' role='status'>设置已保存</div>";
  page += "<form method='post' action='/settings'>";
  page += "<h2>我的三件日课</h2><p class='hint'>每项最多 8 个汉字。留空保留原名。</p>";
  for (int i = 0; i < HABIT_COUNT; i++)
    page += "<label>日课 " + String(i + 1) + "<input type='text' name='habit" + String(i) + "' value='" + htmlEscape(garden.names[i]) + "' maxlength='8'></label>";
  page += "<h2>天气</h2>";
  page += "<label>城市<input type='text' name='city' value='" + htmlEscape(dashSettings.city) + "' placeholder='如：上海'></label>";
  page += "<h2>可选服务</h2>";
  page += "<p class='hint'>仅在可信局域网填写。密钥框保持原样不修改，清空后保存会删除密钥。</p>";
  page += "<label>GitHub 用户名<input type='text' name='githubUser' value='" + htmlEscape(dashSettings.githubUser) + "'></label>";
  page += "<label>GitHub Token（未读通知）<input type='password' name='githubToken' value='(不变)' autocomplete='off'></label>";
  page += "<h2>AI 用量</h2>";
  page += "<p class='hint'>接口需返回 JSON 中 0 到 100 的数字。留空地址可隐藏。嵌套字段示例：data.percent。</p>";
  page += "<label>显示标题<input type='text' name='usageLabel' value='" + htmlEscape(dashSettings.usageLabel) + "'></label>";
  page += "<label>接口地址<input type='text' name='usageUrl' value='" + htmlEscape(dashSettings.usageUrl) + "' placeholder='https://your.api/usage'></label>";
  page += "<label>Bearer Key<input type='password' name='usageKey' value='(不变)' autocomplete='off'></label>";
  page += "<label>数字字段路径<input type='text' name='usagePath' value='" + htmlEscape(dashSettings.usagePath) + "' placeholder='percent'></label>";
  page += "<h2>待办（einktodo）</h2>";
  page += "<label>API Key<input type='password' name='todoApiKey' value='(不变)' autocomplete='off'></label>";
  page += "<label>接口地址<input type='text' name='todoApiUrl' value='" + htmlEscape(dashSettings.todoApiUrl) + "'></label>";
  page += "<p><button>保存设置</button> <a class='btn' href='/'>返回</a></p></form>";
  page += HTML_FOOT;
  server.send(200, "text/html", page);
}

void handleQuotes()
{
  const bool writing = server.method() == HTTP_POST;
  const bool submitted = writing && server.hasArg("quotes");
  if (submitted && saveQuotesText(server.arg("quotes")))
  {
    server.sendHeader("Location", "/quotes?saved=1");
    server.send(303);
    return;
  }
  String page = String(HTML_HEAD);
  if (writing)
    page += "<div class='banner error' role='alert'>未能保存名言。请检查内容和设备存储，再试一次。</div>";
  else if (server.hasArg("saved"))
    page += "<div class='banner' role='status'>已保存，下次刷新屏幕生效</div>";
  page += "<form method='post' action='/quotes'>";
  page += "<h2>名言库</h2><label>一行一条，随机显示在屏幕底部";
  page += "<textarea name='quotes' rows='12'>";
  page += htmlEscape(submitted ? server.arg("quotes") : loadQuotesText());
  page += "</textarea></label>";
  page += "<p><button>保存名言</button> <a class='btn' href='/'>返回</a></p></form>";
  page += HTML_FOOT;
  server.send(writing ? (submitted ? 500 : 400) : 200, "text/html", page);
}

void startWebUi()
{
  server.on("/", handleRoot);
  server.on("/settings", handleSettings);
  server.on("/quotes", handleQuotes);
  server.on("/refresh", HTTP_POST, handleRefresh);
  server.on("/checkin", HTTP_POST, handleCheckin);
  server.on("/api/status", HTTP_GET, handleApiStatus);
  server.on("/api/checkin", HTTP_POST, handleApiCheckin);
  server.on("/api/quotes", HTTP_GET, handleApiQuotes);
  server.on("/api/quotes", HTTP_POST, handleApiQuotes);
  server.on("/portal", HTTP_POST, handlePortal);
  server.onNotFound([]()
                    { server.send(404, "text/html", "<meta charset='utf-8'>404"); });
  server.begin();
  webUiRunning = true;
  Serial.printf("Web UI: http://%s\n", WiFi.localIP().toString().c_str());
}

void stopWebUi()
{
  if (webUiRunning)
  {
    server.stop();
    webUiRunning = false;
    Serial.println("Web UI stopped");
  }
}

// loop 里调用：处理请求，并避免与 WiFiManager 配网门户的 80 端口冲突
void handleWebUi()
{
  if (wifiManager.getConfigPortalActive())
  {
    stopWebUi();
    return;
  }
  if (!webUiRunning && WiFi.status() == WL_CONNECTED)
    startWebUi();
  if (webUiRunning)
    server.handleClient();
}

#endif
