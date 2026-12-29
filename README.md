# WinKeyIMEFix

解除《Kenshi》游戏内屏蔽 `Win` 键、导致无法按 `Win + Space` 切换中英文输入法的小补丁。

原版 `kenshi_x64.exe` 初始化 `OIS64.dll` 时没有传递键盘参数，`OIS64.dll` 会回退到默认标志 `0x16`（包含 `DISCL_NOWINKEY`），即使无边框窗口也会把 `Win` 键拦死。本插件仅在内存中将该字节改为 `0x06`（去掉 `DISCL_NOWINKEY`），**不修改磁盘上的 `OIS64.dll` 或 `kenshi_x64.exe` 本体**，重启游戏即可用 `Win + Space` 自由切换输入法。

**安装（二选一）：**
- **零前置原版玩家（推荐）**：下载 [Latest Release](https://github.com/wueghbfc/Kenshi-WinKeyIMEFix/releases/latest) 解压，运行纯明文脚本 `Install_Uninstall_Standalone.bat` 输入 `1` 安装（`2` 卸载）；或手动把 `WinKeyIMEFix.dll` 放到游戏根目录，在 `Plugins_x64.cfg` 末尾加一行 `Plugin=WinKeyIMEFix`。
- **已装 `RE_Kenshi` 玩家**：放入 `mods/` 勾选 `WinKeyIMEFix.mod` 即可自动加载。

开源协议：MIT。

---

## English

A tiny dual-mode x64 plugin for *Kenshi* that restores `Win + Space` / IME switching in-game.

Because `kenshi_x64.exe` omits the `w32_keyboard` parameter when initializing `OIS64.dll`, OIS falls back to `0x16` (`DISCL_NONEXCLUSIVE | DISCL_FOREGROUND | DISCL_NOWINKEY`), blocking the Windows key even in Borderless mode. This plugin flips that single byte in memory to `0x06` (removing `DISCL_NOWINKEY`) **without modifying `OIS64.dll` or `kenshi_x64.exe` on disk**.

**Installation (pick one):**
- **Standalone (zero requirements)**: Download the [Latest Release](https://github.com/wueghbfc/Kenshi-WinKeyIMEFix/releases/latest), run the plain-text `Install_Uninstall_Standalone.bat` (`1` install / `2` uninstall), or copy `WinKeyIMEFix.dll` to your Kenshi root and add `Plugin=WinKeyIMEFix` to `Plugins_x64.cfg`.
- **`RE_Kenshi` users**: Enable `WinKeyIMEFix.mod` for automatic loading.

Licensed under MIT.
