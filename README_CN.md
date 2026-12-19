<img src="assets/mapjump.png" width="96" align="right" alt="MapJump">

# MapJump · 磕磕绊绊圆舞曲地图传送

[English](README.md) · [**下载最新版 ZIP**](https://github.com/ddd-Deng/WaltzAndJam-MapJump/releases/latest/download/WaltzAndJam-MapJump.zip) · [版本与校验文件](https://github.com/ddd-Deng/WaltzAndJam-MapJump/releases/latest)

打开**区域地图**，把游戏光标移到想去的地方，按 **F6** 即可传送。可以跨区使用，无需先跑到传送站。

适用于 [《磕磕绊绊圆舞曲》](https://store.steampowered.com/app/2686570/) Steam 版，Windows 64 位。已测试版本为 `27499768`，无需安装额外的 Mod 加载器。

## 安装与启动

**使用前请备份存档。** 原版和 Mod 共用存档，跨区传送可能触发自动保存或改变复活点。

1. 退出游戏，保持 Steam 登录。在 [发布页](https://github.com/ddd-Deng/WaltzAndJam-MapJump/releases/latest) 的 **Assets** 下下载 **WaltzAndJam-MapJump.zip**。标有 **Source code** 的压缩包是给开发者看的源码。
2. 在 Steam 库里右键游戏，点 **管理 → 浏览本地文件**。
3. 解压后只需把 **MapJump.exe** 放到刚打开的目录里，和 **WaltzAndJam.exe** 并排。请保留文件名。

```text
WaltzAndJam/
├── WaltzAndJam.exe
├── MapJump.exe           ← 放在这里
├── UnityPlayer.dll
└── WaltzAndJam_Data/
```

4. **双击 MapJump.exe 启动游戏**，照常读档。可以给它创建桌面快捷方式。以后从 Steam 点「开始游戏」仍会启动原版。

## 操作方法

打开普通菜单里的地图，进入能看清房间的区域地图。鼠标和手柄都能移动光标，确认时需要用键盘。

| 按键 | 功能 |
| --- | --- |
| **F6** | 传送到光标处。第一次可以先选附近一块空地试试。 |
| **F7** | 返回本次启动期间上次传送的出发位置。不会回滚存档或剧情。 |
| **F8** | 切换重叠的候选房间。保持光标不动，在 6 秒内按 **F6** 确认。 |

如果功能键默认控制音量、亮度等，需要配合 **Fn**。请等地图缩放、过场动画和加载结束后再操作。

## 注意事项

- **落点**　程序会检查地面和角色周围的空间。多层房间可能落到另一层，传送时请留意陷阱和剧情触发区域。
- **跨区**　游戏会先通过原版传送站加载目标区域。如果目标附近没有合适的落点，会停在目标区域的传送站。同区没有合适落点时，角色留在原处。
- **首次运行**　建议使用可写的本地 NTFS 游戏目录。启动器会自动创建指向 `WaltzAndJam_Data` 的目录联接 `MapJump_Data`。两个目录指向同一份游戏文件，**切勿清空里面的内容**。
- **更新与停用**　遇到未经测试的游戏版本，启动器会先提示。游戏换盘后，请检查联接是否仍指向正确位置。想停用时直接从 Steam 启动原版即可。
- **问题反馈**　提示语言跟随 Windows，支持中文和英文。如遇异常，可在 [Issues](https://github.com/ddd-Deng/WaltzAndJam-MapJump/issues) 提供游戏版本、房间和 `MapJump.log` 中相关的几行记录，分享前请去掉个人路径。

## 编译与测试

Windows 下需要 PowerShell 7.2 以上版本和 64 位 MinGW-w64 工具链。确认 `g++` 和 `windres` 在 PATH 中，然后从仓库根目录执行

```powershell
./build.ps1
./tests/smoke.ps1
```

`dist` 下会生成发布包和 SHA-256 校验文件。测试使用模拟地图，在 `build` 下检查压缩包、放错目录、首次启动和联接冲突，不会启动游戏。在真实游戏目录执行 `MapJump.exe --check` 会准备目录联接并检查地图能否读取，不会启动 Unity。

[实现说明](docs/Architecture.md) · [自动构建与发布](.github/workflows/release.yml)

## 许可与致谢

由 ddd-Deng 使用 OpenAI Codex 制作，大部分实现代码由 Codex 生成。项目采用 [MIT 许可](LICENSE)。本项目为玩家制作，与游戏开发商和发行商无隶属关系。游戏本体和原版资源不随项目分发，也不在此许可范围内。
