# R08 碰撞箱与穿模复查

对应第 3249–3501 帧，帧率 24 fps。选择下方文件下载，或在文件页面点 **Download raw file**。视频、报告、Blender 场景及验收包采用 Git LFS 保存，GitHub 自动生成的源码压缩包可能仅含文件指针。

| 下载 | 内容 |
| --- | --- |
| [预览视频 · 7.2 MiB](https://github.com/spdore/Origin3D/raw/refs/tags/r08-hitboxes/reports/r08/R08-hitboxes.mp4) | 253 帧主机位与局部线框对照，无音轨 |
| [视觉复核 · 16 MiB](https://github.com/spdore/Origin3D/raw/refs/tags/r08-hitboxes/reports/r08/R08-visual.pdf) | 9 页，包含左髋、右肘剖面和指尖间隙 |
| [左髋动画 · 20 MiB](https://github.com/spdore/Origin3D/raw/refs/tags/r08-hitboxes/reports/r08/R08-hip.blend) | 打开后停在第 3309 帧，可拖动时间轴检查全部 253 帧 |
| [双角色动画 · 158 MiB](https://github.com/spdore/Origin3D/raw/refs/tags/r08-hitboxes/reports/r08/R08-motion.blend) | 8 个场景，在场景 08 可查看全部 477 个碰撞箱 |
| [验收包 · 96 MiB](https://github.com/spdore/Origin3D/raw/refs/tags/r08-hitboxes/reports/r08/R08-package.zip) | 含 10 个单帧场景、左髋动画、复测数据、视频、报告、补丁和重建脚本。双角色动画单独下载 |
| [逐帧统计](https://github.com/spdore/Origin3D/blob/r08-hitboxes/reports/r08/verification.csv) | 每个整帧的修复前后计数与采样结果 |
| [SHA-256 校验值](https://raw.githubusercontent.com/spdore/Origin3D/r08-hitboxes/reports/r08/SHA256SUMS.txt) | 五个大文件的完整性校验 |

两个动画文件均用 Blender 4.3.2 保存，内含整帧几何与动画，打开时无需执行外部脚本。只看左髋可选择精简版。需要全部复核材料时，下载验收包与双角色动画，解压验收包后阅读其中的 `BLENDER.md`。

## 复查结论

骨盆与左大腿从 65 帧、2,385 对相交三角形降至 0。按 1/32 帧检查 8,096 个采样（含整帧），另查 1,012 个快门采样。人物局部自交、人物与怪兽、角色与楼体、角色与街道物件四项均未检出穿越。

同步调整了怪兽动作与街景布局，跟随机位的构图会有变化。结论限于离线采样，未进行原片逐像素比对或 Windows 实时性能测试。范围和排除项见报告第 8 页。

## 使用 Git LFS 下载

安装 Git LFS 后，在新目录中运行以下命令。

```bash
git lfs install
git clone --depth 1 --branch r08-hitboxes https://github.com/spdore/Origin3D.git Origin3D-R08
cd Origin3D-R08
git lfs pull
cd reports/r08
sha256sum -c SHA256SUMS.txt
```

[修复提交](https://github.com/spdore/Origin3D/commit/178ba546b96c7e648464926dc4407c740a70294b) · [编译与复查说明](https://github.com/spdore/Origin3D/blob/178ba546b96c7e648464926dc4407c740a70294b/README.md#碰撞箱与穿模检查)
