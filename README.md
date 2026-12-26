# Origin3D · R08

Windows 上的 C++17 / Direct3D 11 程序化三维短片重建项目。仓库包含三维几何、材质与光照、镜头与动作参数、HLSL 着色器、逐帧评估工具和 R08 的历史数据。

**换机后从 [HANDOFF-R08.md](HANDOFF-R08.md) 继续。** 当前重点镜头 S15 为第 1950–2209 帧，共 260 帧，按 24 fps 约 10.83 秒。全片时间轴已有初版，逐像素还原和 2K 实时帧率目标仍在推进。

## 快速开始

在 Windows x64 安装 Visual Studio 2022 或 Build Tools，选择「使用 C++ 的桌面开发」和 Windows SDK。需要支持 Direct3D 11 的显卡。核心渲染路径无需 Blender 或原片。

```powershell
git clone https://github.com/spdore/Origin3D.git
cd Origin3D
.\build.cmd
.\bin\render.exe series 0 2560 2175
```

单帧输出到 `work\g2175.bmp`。用 `.\player.cmd` 编译交互程序，手动启动 `.\bin\Origin3D.exe` 可查看画面。可选的 Blender 脚本位于 [studio](studio)。

[历史评估数据](baselines/R08) 可直接读取。原始参考视频和声音单独保管。只有重新做原片对比、拟合及原声导出时才需要在本地补齐素材，路径见交接文档。
