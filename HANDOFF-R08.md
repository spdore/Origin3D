# R08 换机交接

## 从这里接手

先看 [README](README.md) 的构建步骤。源码和现有拟合结果都在 [src](src)，不需要从头标定。内部帧号从 0 开始，原片 1104×622，24 fps，共 3964 帧。区间参数的结束帧不包含在内。

| 模块 | 入口 |
| --- | --- |
| 分镜、场景、动作 | `src/timeline.h`、`src/scene.h`、`src/battle.h` |
| 几何与角色 | `src/geometry.h`、`src/hero.h`、`src/mask.h`、`src/digits.h`、`src/beast.h` |
| GPU 管线和局部拟合 | `src/gpu.h`、`src/field_keys.h` |
| 离线输出和对比 | `movie.cmd`、`verify.cmd`、`gauge.cmd` |
| 历史逐帧数据 | [S15](baselines/R08/r8.csv)、[全片初版](baselines/R08/base24.csv) |

## 上次停下的位置

S15 区间 [1950, 2210) 以 2560×1440 输出，五次时间采样。历史 RGB MAE / SSIM 从初版 32.59 / 0.6454 变为 R05 的 23.45 / 0.6909，R08 为 23.04 / 0.6942。该结果只代表这段镜头。压缩损失使原始三维资产和光照无法唯一确定，现有结果是近似重建。R08 的 2K 60 fps 与 165 fps 尚未验收。

1. [3249, 3502) 已复查。接下来处理 2792–2804、2816–2820 的踢腿和 3012–3017 的手臂与胸部相交。
2. S15 的 260 个整数帧通过了局部自交回归检查。S15 的头盔、角色间碰撞与子帧仍需单独检查。
3. 继续逐镜调整姿态、相机、表面与环境光。优先保持几何连续，避免远近切换时资产突然出现。区分可量测误差和推测补全的细节。

```powershell
.\crossing.cmd
New-Item -ItemType Directory -Force reports | Out-Null
.\bin\crossing.exe 2 reports\next-final.csv range 3249 3502 1
```

## 第 3249–3501 帧复查记录

这次修改保留了 R08 历史基线。左髋按躯干俯角调节接缝，右肘在松手时略微展开。脚踝高度在膝部逆解前约束。怪兽的抓握、转身与翻落修正见 `src/throw_motion.h` 和 `src/throw_keys.h`。楼体、车、信号灯与静态碎石位置也有调整。切镜时间不变，跟随怪兽的机位构图会变化。

按 [碰撞箱与穿模检查](README.md#碰撞箱与穿模检查) 运行 `.\hitboxes.cmd check`。整帧人物自交、角色间、角色与楼体、角色与街道物件的相交帧数分别从 68、192、100、169 降至 0。其中骨盆与左大腿原有 65 帧共 2,385 对相交。四项也按 1/32 帧和每帧四个额外快门时刻复查过。采样检查不保证连续时间内绝无穿越。

第 3309 帧的左髋在镜头外，复查时用侧视或剖面。第 3386 帧的第 3 个快门采样（`--index 2`）适合检查左手与爪尖。每次改动动作或拓扑后重新生成箱体表和场景桥接库。此次使用 CPU 网格检查和 Blender 离线复核，未做原片逐像素对比或 Windows 实时性能验收。

## 可选的参考素材

将自己保管的原片放在仓库的同级目录 `..\input\111.mp4`。例如 `D:\Projects\Origin3D` 和 `D:\Projects\input\111.mp4`。在仓库根目录运行以下命令，预留至少 5 GB 空间。

```powershell
.\extract.cmd
Copy-Item -LiteralPath .\work\audio.pcm -Destination .\bin\sound.pcm
.\gauge.cmd
.\bin\gauge.exe next15 2560 1950 2210 1 22 2
```

提取生成的 `work\source.yuv` 为 4,083,046,848 字节。缓存和音频仅供本机使用。若没有原片，可直接继续建模、调光和动作修正。历史 `calibrate.ps1` 会覆盖部分已有参数，运行前先保存当前修改。S15 专用场参数可以用 `.\field.cmd build` 和 `.\bin\field_fit.exe 704 3 15` 在本机重新生成，核对 `work\field_keys.h` 后再决定是否更新源文件。
