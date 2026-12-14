# 墨水盆景 Windows 客户端

在电脑上查看三项日课、累计浇水和连续天数，完成打卡或编辑名言。数据读写的是同一台墨水屏。改日课名称和天气城市，请打开设备浏览器端的 `/settings`。

## 从源码生成客户端

需要 Windows、.NET Framework 的 C# 编译器和 Windows Forms 等程序集。脚本先查找 Framework64，再查找 Framework。仓库中已有的 `windows-app/InkGarden.exe` 可能早于源码改动；请运行本次编译得到的 **bin 目录版本**。

从仓库根目录打开 PowerShell，检查 [构建脚本](build.ps1) 后执行：

```powershell
.\windows-app\build.ps1
```

脚本编译客户端和 `DeviceClientTests.exe`，并自动运行[客户端测试](DeviceClientTests.cs)。确认编译及测试通过后，启动：

```powershell
.\windows-app\bin\InkGarden.exe
```

若已在 `windows-app` 目录，命令分别为 `.\build.ps1` 和 `.\bin\InkGarden.exe`。这些测试不能代替与实体设备的联调。

## 连接设备

1. 先按[固件配网说明](../README.md)让墨水屏联网，确保电脑和设备位于同一可信局域网。
2. 在客户端填 `http://einktodo.local` 后点「连接」。如果电脑不能解析这个名字，就填设备的局域网 IP，例如 `http://192.168.1.50`。示例 IP 需要换成你自己的。
3. 核对连接状态和今天的日课。地址变更后先重新连接，再点「浇水」或「保存名言」。点「刷新状态」可核对设备上的完成数。
4. 编辑名言时一行写一句；保存会替换设备上的整份名言。重新连接前先把未保存的内容另存一份。

**连接失败怎么办？** 用同一台电脑在浏览器打开设备地址加 `/api/status`。能看到三项日课的 JSON，说明设备接口可以访问；请核对客户端里的地址和版本。浏览器也打不开，则检查设备是否仍在配网、IP 是否改变，或电脑与设备所在的网络是否相互隔离。

设备管理接口没有登录验证，不要对公网开放。本机的最近设备地址保存在 `%LOCALAPPDATA%\InkGarden\device.txt`。请求逻辑见 [DeviceClient.cs](DeviceClient.cs)，窗口与交互见 [InkGardenApp.cs](InkGardenApp.cs)。
