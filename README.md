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

## 碰撞箱与穿模检查

在仓库根目录运行 `.\hitboxes.cmd check`，即可编译 CPU 检查工具并复查第 3249–3501 帧。它会在 `reports` 下写出 `r08-self.csv`、`r08-actors.csv`、`r08-buildings.csv`、`r08-street.csv` 和 `r08-actors-boxes.csv`。任一检查失败或发现相交时，批处理返回非零状态。

单独运行 `.\hitboxes.cmd` 只编译。下列命令分别检查人物局部自交、人物与怪兽、两者与楼体、两者与街道物件。起始帧包含在内，结束帧不包含在内。

```powershell
.\hitboxes.cmd
.\bin\hitboxes.exe reports\body 3249 3502 1 --self --verify --strict
.\bin\hitboxes.exe reports\actors 3249 3502 1 --boxes --verify --strict
.\bin\hitboxes.exe reports\buildings 3249 3502 1 --buildings --strict
.\bin\hitboxes.exe reports\street 3249 3502 1 --street --strict
```

- `--shutter` 将每个输入帧换成 24 fps 下的四个额外快门时刻，按切镜边界限幅。用步长 `0.03125` 且不加 `--shutter` 可按 1/32 帧采样。
- `--boxes` 另存 `*-boxes.csv`，含每个有向包围盒的角色、部位、形状实例、索引起点、三角形数、世界坐标中心、三个单位轴和半尺寸。箱体随形变更新，编号仅在当前采样中标识箱体。
- `--verify` 检查顶点包围和索引覆盖，关闭碰撞箱筛选后逐组复核相交数。`--strict` 在输出全部记录后对穿模返回状态 2。两种模式遇到目标几何缺失都会报错。默认模式便于排查，读取主表的 `pairs` 判断相交。

包围盒重叠后再检测三角形内部穿越，同一箱内的自交也会检查。人物自交沿用 `crossing` 模式 2 的范围，排除头盔和胸灯组件。角色之间及角色与环境的检查包括这两个组件。街道检查覆盖路面、车辆、信号灯和静态碎石，排除路面标线、烟尘和动态特效。此工具做离线几何验证，不会在播放时改变动作。

用 Blender 后台导出可旋转的单帧场景。以下示例使用上面的 `actors-boxes.csv`，先编译与检查工具同版本的场景桥接库。

```powershell
.\studio.cmd
blender -b --factory-startup --python-exit-code 1 -P studio\hitboxes.py -- reports\actors-boxes.csv 3309 reports\hip-3309.blend --parts pelvis left_thigh left_knee left_shin left_foot
```

默认显示人物。用 `--actor beast` 显示怪兽，或用 `--actor both --parts left_hand left_claw` 对照两者。快门表还需指定 `--index 0` 至 `--index 3`。每个部位的线框都可单独隐藏，选中线框可查看半尺寸、索引范围和对应检查中的相交对数。

从楼体或街道的箱体表导出时，用 `--actor scene` 同时查看角色和环境，`--view top` 和 `--view side` 分别指定俯视与侧视。两个角色有同名部件时可加归属前缀，例如 `hero.right_forearm`。

```powershell
.\bin\hitboxes.exe reports\tower 3412.5 3413 1 --buildings --boxes --verify --strict
blender -b --factory-startup --python-exit-code 1 -P studio\hitboxes.py -- reports\tower-boxes.csv 3412.5 reports\tower.blend --actor scene --parts right_hand hero.right_forearm east_towers --view top
```

### Linux 后台复查

在 Linux 上可直接用 GCC 构建两个 CPU 检查工具。最后两条命令仅在需要导出 Blender 场景时运行。

```bash
mkdir -p bin work reports
g++ -std=c++17 -O2 -Wno-narrowing src/crossing.cpp -o bin/crossing
g++ -std=c++17 -O3 -Wno-narrowing src/hitboxes.cpp -o bin/hitboxes
bin/hitboxes reports/hip 3309 3310 1 --self --boxes --verify --strict
g++ -std=c++17 -O2 -Wno-narrowing -fPIC -shared src/stage.cpp -o bin/libOriginBridge.so
blender -b --factory-startup --python-exit-code 1 -P studio/hitboxes.py -- reports/hip-boxes.csv 3309 reports/hip-3309.blend --parts pelvis left_thigh left_knee left_shin left_foot
```
