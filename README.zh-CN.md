# Ymir

[English](README.md) | **简体中文**

[![Stable release](https://github.com/ymir-emu/Ymir/actions/workflows/stable-release.yaml/badge.svg)](https://github.com/ymir-emu/Ymir/actions/workflows/stable-release.yaml) [![Nightly release](https://github.com/ymir-emu/Ymir/actions/workflows/nightly-release.yaml/badge.svg)](https://github.com/ymir-emu/Ymir/actions/workflows/nightly-release.yaml) <a href="https://discord.gg/NN3A7n5dzn">![Discord Shield](https://discord.com/api/guilds/1368676375627694341/widget.png?style=shield)</a> <a href="https://patreon.com/StrikerX3">![Patreon Shield](https://img.shields.io/badge/Patreon-F96854?style=flat&logo=patreon&logoColor=white)</a>

一款持续开发中的世嘉土星（Sega Saturn）模拟器。

加入 [Discord 社区](https://discord.gg/NN3A7n5dzn)。

查看官方游戏兼容性列表：[兼容性表格](https://docs.google.com/spreadsheets/d/1SLZzL9LelSlpEmTKy8cjaQnE7mew2uW1rfCgcekO58Q/edit?usp=sharing)。

获取上游最新构建：[稳定版](https://github.com/ymir-emu/Ymir/releases/latest)、[每日构建版](https://github.com/ymir-emu/Ymir/releases/latest-nightly)。

> [!IMPORTANT]
> **Windows 用户**：运行模拟器前请务必安装最新版 [Microsoft Visual C++ 运行库](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist)（[x86_64 安装包](https://aka.ms/vc14/vc_redist.x64.exe)、[AArch64/ARM64 安装包](https://aka.ms/vc14/vc_redist.arm64.exe)），否则启动时可能直接崩溃。
>
> **macOS 用户**：由于应用使用临时签名（ad-hoc），首次运行如提示无法验证开发者，请参考 [Apple 官方说明](https://support.apple.com/guide/mac-help/open-a-mac-app-from-an-unknown-developer-mh40616/mac) 允许打开。
>
> **Linux 用户**：若使用 Flatpak 版本，请先[授予文件系统访问权限](TROUBLESHOOTING.md#game-discs-dont-load-with-the-flatpak-release)，否则无法正常加载游戏镜像。

<div class="grid" markdown>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/cd-player.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/sonic-r.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/virtua-fighter-2.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/radiant-silvergun.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/panzer-dragoon-saga.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/nights-into-dreams.png"/>
  <img width="100%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/debugger.png"/>
</div>

## 主要特性

- 支持加载 MAME CHD、BIN+CUE、IMG+CCD、MDF+MDS、ISO 光盘镜像
- 自动识别 IPL（BIOS）ROM 并自动切换主机区域
- 支持双人游玩、多种土星外设与完全自定义按键映射
- 支持扩展备份记忆卡（Backup RAM）、DRAM 加速卡及 ROM 卡带
- 内置存档管理器，支持导入/导出存档以及在机身内存与记忆卡间互传
- 向前兼容的即时存档（Save States）
- 支持游戏回溯（60 fps 下最长 1 分钟）、加速运行及逐帧前进/后退
- 低输入延迟全屏模式，支持可变刷新率（VRR）
- 画面增强：软件 VDP 内部高分辨率缩放（`1x`–`4x`）、高分辨率隔行转逐行（Deinterlace）及网点透明多边形平滑渲染
- 可选底层 CD Block 模拟（LLE）
- **MPEG 电影卡（Movie Card）HLE 模拟**：支持 MPEG-1 视频叠加、EXBG `$A1` 显示窗口定位、`$90` VSYNC 状态计数及 MP2 实时混音
- **内置金手指引擎与数据库**：内嵌土星金手指库、换盘自动匹配游戏、完整 Action Replay 条件码支持、RetroArch `.cht` 导入导出与实时内存搜索器
- 功能丰富的内置调试器（持续完善中）

支持 Windows 10 及以上、macOS 12（Monterey）及以上、主流 Linux 发行版与 FreeBSD，兼容 x86-64 与 ARM 处理器。

## 使用说明

Ymir 为绿色免安装软件，下载解压后直接运行即可。建议安装最新显卡驱动以启用 Direct3D 或 Vulkan 后端。

命令行参数可通过 `ymir-sdl3 --help` 查看：

```
Ymir - Sega Saturn emulator
Usage:
  Ymir [OPTION...] path to disc image

  -d, --disc arg      指定土星光盘镜像路径 (.ccd, .chd, .cue, .iso, .mds)
  -p, --profile arg   指定配置与数据目录
  -u, --user          强制使用系统用户目录作为配置目录
  -h, --help          显示帮助信息
  -f, --fullscreen    以全屏模式启动
  -P, --paused        以暂停状态启动
  -F, --fast-forward  以加速模式启动
  -D, --debug         启动时开启调试日志追踪
  -E, --exceptions    捕获所有未处理异常（用于排查崩溃）
```

参数区分大小写（小写 `-p` 指定配置目录，大写 `-P` 为暂停启动）。直接传入镜像路径即可自动加载游戏（`-d`/`--disc` 可省略）。

### BIOS 与 ROM 放置位置

- **IPL（BIOS）ROM（必需）**：首次运行后将土星 BIOS 放入配置目录下的 `roms/ipl` 文件夹。模拟器会自动扫描并匹配当前光盘区域的 BIOS，也可在 **Settings > IPL** 中手动指定。
- **CD Block ROM（仅 LLE 模式需要）**：开启底层 CD Block 模拟时，请将 CD Block ROM 放入 `roms/cdb` 目录。

## 软件 VDP 画面增强

- **内部高分辨率缩放（`1x`–`4x`）**：在 **Settings > Video** 中可将软件 VDP 渲染分辨率提升至最高 4 倍。
- **去隔行 / 逐行渲染**：针对高分辨率隔行画面提供可选逐行渲染。
- **透明网点多边形**：将原机抖动网点（Mesh）渲染为平滑半透明效果。

## MPEG 电影卡（Movie Card）模拟

Ymir 内置世嘉土星 MPEG 电影卡（Video CD Card）的 HLE 模拟，支持依赖电影卡播放过场动画的游戏。

### 实现要点

- 将匹配 MPEG 音视频分区的光盘扇区直接送入内置 MPEG-1 解码器（[pl_mpeg](https://github.com/phoboslab/pl_mpeg)）。
- 每次 VBlank 将解码视频帧叠加至 VDP 软件渲染帧缓冲，完整支持 EXBG `$A1` 窗口坐标与尺寸裁剪/定位。
- 实时解码 MP2 音频并混入 SCSP 音频输出流。
- 完整实现 `$90 MpegGetStatus` 的视频状态字（`CR3`）与 VSYNC 操作间隔计数器（`CR4`），支持播后自动切回 Mode 1 普通数据读取以及 system-end 自动断开流连接。
- 通过内置游戏数据库为需要的游戏自动启用电影卡，已实现全部 20 条 MPEG CDC 命令（`0x90`–`0xAF`）及 `GetMpegROM`（`0xE2`）。

### 已验证游戏

| 游戏 | 光盘编号 | 状态 |
|------|---------|------|
| 露娜：银河之星完全版（日版 MPEG 版） | `T-27904G` | 可游玩 — 视频与音频播放正常、支持 Start 跳过与多段 FMV 连续播放 |
| Vatlva（日版 Rev A） | `T-31501G` | 可游玩 — 原始视频 ES 流、主机同步解码（`$97`）、正常过渡到标题画面 |
| Moon Cradle（日版） | `T-9109G` | 可游玩 — MPEG-PS 流、VSYNC 节拍解码、EXBG `$A1` 窗口（开场 288×160 / 游戏内 160×120）、支持 Start 跳过与自然播完进入主菜单 |

> [!NOTE]
> MPEG 电影卡模拟仍在持续完善中，其他需要电影卡的游戏（如《格兰蒂亚》、《Road Avenger》、《True Love Story》等）可能尚未完全兼容。

## 金手指引擎与内置数据库

通过菜单 **System > Cheat manager** 打开金手指管理器。

- **内置土星金手指数据库**：直接内嵌由 [libretro-database](https://github.com/libretro/libretro-database)（CC BY-SA 4.0）与 Redump 编号表编译生成的 **133 款游戏、1,175 条可用金手指**。
- **换盘自动匹配**：加载光盘镜像时自动按 **产品编号**（自动兼容美版 `MK-` 前缀差异）→ **镜像文件名** → **IP.BIN 游戏标题** 匹配对应金手指并加载（默认关闭，勾选即生效）；换盘或弹盘时自动清空上一款游戏的激活码，避免串改内存。
- **完整 Action Replay 与原始格式支持**：支持土星 Action Replay 写入码（`16`/`10` 16 位、`36`/`30` 8 位）、条件判断码（`D6`/`D0` 相等、`E6`/`E0` 不等）、RetroArch `+` 号拼接格式、自动忽略实体卡专用 Master Code（`F6`/`B6`），同时兼容原始十六进制地址。
- **自定义 `.cht` 与一键导出**：可将任意 RetroArch `.cht` 文件放入 `<profile>/cheats/` 目录（自动加载且优先于内置库），也可点击 **Save to .cht** 将当前列表或搜索出的金手指保存为 `.cht` 文件。
- **全库检索与列表过滤**：内置 **Browse database...** 窗口支持按游戏名或编号手动选用跨区/汉化版金手指；列表支持关键词实时过滤。
- **内存搜索器**：提供类似 Cheat Engine 的 8/16/32 位 WRAM 扫描器，支持精确值、大小比较及变化量筛选，支持自动刷新数值与一键 **Freeze** 锁定。

## 故障排查

如遇到崩溃或运行异常，请参阅 [TROUBLESHOOTING.md](TROUBLESHOOTING.md)。

## 编译指南

请参阅 [COMPILING.md](COMPILING.md)。

## 支持上游开发

如果你喜欢 Ymir 并希望支持上游原作者（@StrikerX3）：
- [Patreon](https://www.patreon.com/StrikerX3) 持续赞助
- 巴西地区 PIX 单次捐赠：可在 Discord 询问作者
