# 墨水盆景 · 电子纸习惯花园

每天读几页书、动一动、早点睡。完成一项，就给 7.5 寸三色电子纸上的植物浇一滴水。屏幕同时显示天气和一句名言。手机浏览器就能管理，Windows 客户端可选。

**第一次使用？** 已经有设备，直接看「联网与第一次打卡」。自己组装，先核对开发板、屏幕和接线。电脑上想用独立窗口，见 [Windows 客户端](windows-app/README.md)。

## 联网与第一次打卡

1. 第一次开机若未连上已保存的 Wi-Fi，按屏幕提示连接设备热点。未弹出配网页时，打开屏幕给出的地址。热点名称和口令配置见 [src/config.h](src/config.h)。
2. 选择家里的 Wi-Fi 并保存。手机切回与设备相同的局域网，打开 `http://einktodo.local`。打不开就改用 `http://设备IP`，IP 可从设备屏幕或路由器的设备列表查到。
3. 打开「盆景设置」改好三项日课和天气城市。等设备联网校时后，回首页点一项「浇水」。例：今天第一次完成阅读，首页应从 0/3 变为 1/3，阅读显示「今天已完成」。
4. 打开名言页，一行写一句。保存会更新整份名言，编辑前先读出原内容。

管理页和客户端接口没有登录验证，使用 HTTP。只在可信局域网使用，不要把设备端口转发到公网。对外分享串口记录前，请先检查并移除网络信息和密钥。

| 想做什么 | 浏览器中的路径 |
| --- | --- |
| 打卡、看成长阶段和设备状态 | `/` |
| 改日课和城市 | `/settings` |
| 编辑名言 | `/quotes` |
| 只读检查连接 | `/api/status`，正常时返回含 `habits` 数组的 JSON |

**怎么计数？** 每项每天最多浇一次，三项合计最多三滴。累计达到 2、6、15、30、60 滴分别升到第 2 至第 6 阶段。漏一天不扣累计值，下次完成该项时连续天数从 1 开始。设备按 [默认 UTC+8](src/clock.h) 划分日期。日课和名言分别写入设备的 LittleFS 文件 `/garden.json` 和 `/quotes.txt`；擦除闪存或格式化前先备份。当前固件在挂载失败时会尝试格式化，不能当作永久备份。

## Windows 客户端如何确认打卡

换设备地址后，先点「连接」核对三项日课。点「浇水」后如果提示「打卡结果未知」，请先点「刷新状态」，不要重复提交。旧版设备返回 409 时，客户端会再查一次状态。

![Windows 客户端打卡机制图：先核对日课，再提交一次；结果不明时先刷新，不自动重发](docs/windows-client-flow.svg)

## 组装前核对

> **先不要把按钮接到 GPIO16 或直接接地。** 旧版 ESP8266 固件曾主动驱高该脚；部分 ESP32 WROVER 模组的该脚由 PSRAM 占用。本版两个默认构建均停用实体按钮。可通过网页或 Windows 客户端打卡。

面板目标分辨率为 800 × 480。下表列的是固件的屏幕控制脚，不是完整电路图。接电前请按屏幕驱动板与开发板资料另行核对供电、地线、SPI 数据线和时钟线。不要仅凭尺寸选择屏幕驱动。

| PlatformIO 环境 | 目标板 | 屏幕驱动类 | CS | DC | RST | BUSY |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| `esp8266` | `esp12e` | `GxEPD2_750c_GDEW075Z08` | 15 | 4 | 2 | 5 |
| `esp32` | `esp-wrover-kit` | `GxEPD2_750c_Z08` | 15 | 27 | 26 | 25 |

表中数字为 GPIO 编号。实际选择见 [platformio.ini](platformio.ini) 与 [屏幕初始化](src/display.h)。带 `_classic` 后缀的环境是旧版待办显示路径，不是习惯花园。ESP8266 构建会运行 [面板适配脚本](scripts/patch_fpc8612.py)，修改本项目依赖目录中的 GxEPD2 驱动副本。

## 编译与烧录

安装 Git 和 PlatformIO Core，确认终端能运行 `pio`。以下从 Windows PowerShell 开始，示例使用 ESP8266。若用 ESP32，在编译和烧录两行把 `esp8266` 改为 `esp32`。

```powershell
git clone https://github.com/Caius-Lu/e-ink-habit-garden.git
cd e-ink-habit-garden
pio run -e esp8266
pio device list
```

确认编译成功、开发板型号和串口无误。下面两行的 `COM3` 都换成实际端口。上传会替换板上固件；只想检查编译时不必执行。

```powershell
pio run -e esp8266 -t upload --upload-port COM3
pio device monitor --port COM3 --baud 115200
```

串口监视器中发送 `portal` 并回车可重新配网，发送 `fr` 可要求刷新。配网时管理页暂时停用，联网后再打开。再次烧录前先关闭占用串口的监视器。

## 开发与排查

- **网页能打开，日期或打卡不对**：先检查设备时间和网络校时。城市只影响天气，不改变打卡时区。
- **只有天气不显示**：确认城市名称可解析，设备能访问 Open-Meteo。天气请求见 [src/weather.h](src/weather.h)。
- **没有开发板**：装好本机 C++ 编译器后，在仓库根目录运行 `pio test -e native`，测试[打卡与成长规则](test/test_habit_logic/)。这不验证实际刷屏、Wi-Fi 或断电保存。

| 要改的功能 | 从哪里读 |
| --- | --- |
| 打卡、连续天数、成长阶段 | [规则](src/habitLogic.h)、[存储](src/habitGarden.h) |
| 设备启动、校时、配网 | [主循环](src/main.cpp)、[联网](src/network.h) |
| 画面与管理页 | [电子纸布局](src/dashboard.h)、[网页与接口](src/webui.h) |

## 来源与许可

项目从 [einktodo](https://einktodo.com) 待办显示方案扩展而来。仓库附 [MIT 许可证](LICENSE)（© 2024 Eson Wong）；[ImageData.h](ImageData.h) 保留 Waveshare 团队的原始许可说明。
