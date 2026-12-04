# 独立功能展示与操作说明

更新日期：2026-12-04。Windows x64、C++20、OpenGL 4.5 Core。使用 CLion 附带 MinGW/CMake/Ninja。

## 页面与语言

左侧显眼位置列出三个页面：模型基准（默认）、赛璐璐、水面。每次仅显示选中效果，赛璐璐只是可扩展风格库的第一个选项；水面页面不叠加卡通/描边。切页不重置相机。三个页面使用同一份 Stanford Bunny、位置/尺度和灯光；仅切换算法与必要介质。

默认中文，左上角 English/中文 按钮即时切换全部主要控件、说明和操作提示。使用本机 `C:/Windows/Fonts/msyh.ttc`，不分发系统字体；若缺失则回退英文并记录日志。CLI 可用 `--language zh|en`。

右下角常驻摄像机提示，不会随左栏滚动消失：按住右键移动鼠标转向，同时 WASD 移动、Q/E 升降、Shift 加速；松开右键或按 Esc 释放鼠标后操作面板。

## 构建与启动

CLion 打开仓库根目录，Toolchains 选择 Bundled MinGW，CMake 使用自带 CMake/Ninja，构建类型 Release，目标 `renderer_lab`。可以导入根目录 `CMakePresets.json`；IDE 生成器/工具链由本机 CLion 设置提供，不在仓库硬编码安装路径。

终端可用：

```powershell
./tools/build.ps1
./build/clion-release/renderer_lab.exe
```

脚本优先使用正在运行的 CLion，找不到完整工具链时查找默认安装目录中的可用 CLion；可显式传 `-ClionHome '你的安装目录'`。依赖首次联网下载；如需要代理，可传 `-Proxy 'http://你的代理地址:端口'`，仅对当前构建过程有效。构建脚本复制 GCC 运行库到程序旁，避免直接启动缺 DLL。

依赖锁定并校验 SHA256。着色器、第三方许可随构建复制到程序目录，工作目录可与源码目录不同。修改着色器后重新构建会复制新版本；当前不支持热重载。双击根目录 `Run-Renderer.cmd` 可直接运行已构建程序；不存在时先构建。

## 真实已有能力

- 统一 Stanford Bunny 原始扫描网格，35,947 顶点、69,451 三角形；中性地面与底座由程序生成。模型归属和使用条件见 [模型记录](../assets/models/README.md)。
- 鼠标右键捕获、相对朝向 WASD、Q/E 升降、Shift 加速、Esc 释放；窗口失焦退出捕获。相机限俯仰，组合移动归一化，速度按时间计算。
- 分段漫反射（2–6 档）、阈值镜面亮斑、可切换连续 Blinn–Phong 对照。
- 深度/法线邻域边缘检测与描边宽度；水面使用独立材质标记避免内部波纹误描边。
- 方向光深度阴影及 3×3 PCF。HDR 浮点颜色、指数曝光映射与近似 gamma 显示变换。
- 四组解析 Gerstner 风格波浪、解析切线/法线、平面反射、屏幕空间折射扰动、深度差吸收近似、Fresnel 与岸边泡沫近似。
- 水面开关、水位、振幅、折射强度、反射/泡沫开关、暂停/重置/单步；反射相机与裁剪平面跟随水位。保存/恢复当前会话中的相机视角。
- 低/中/高质量：内部比例 0.65/0.85/1.0，反射相对比例 0.30/0.45/0.65，阴影 512/1024/2048，水网格每边 64/112/160 段。效果开关独立于该资源质量档位。
- 滚动 FPS、帧时间曲线、CPU 渲染提交时间和异步 GPU shadow/reflection/opaque/water/post/total 时间；GPU total 不包含 UI、swap、CPU 分配，不能代替整帧墙钟时间。

## 截图和重复运行

```powershell
./build/clion-release/renderer_lab.exe --hidden --frames 180 --freeze --demo model --language zh --capture captures/model.png
./build/clion-release/renderer_lab.exe --hidden --frames 180 --freeze --demo toon --language zh --capture captures/toon.png
./build/clion-release/renderer_lab.exe --hidden --frames 180 --freeze --demo water --language en --capture captures/water.png
./build/clion-release/renderer_lab.exe --hidden --frames 720 --freeze --no-ui --demo water --benchmark benchmark-results/high.csv
./build/clion-release/renderer_lab.exe --hidden --frames 150 --smoke --capture captures/smoke.png
```

可用 `--quality low|medium|high`、`--reflection 0|1`、`--width`、`--height`。`--freeze` 将波浪时间固定为 1.8 秒；有限帧回放不接受自由导航，非冻结时每帧按 1/60 秒确定采样推进。`--smoke` 自动切换质量/效果并调整窗口尺寸，仅用于状态切换验证。

CSV 排除前 120 帧，记录逐帧墙钟、CPU 提交、水面时间、各 GPU pass 与异步样本 ID；未完成/重复 GPU 读取记 -1。GPU 结果可能来自更早帧，不把 CPU/GPU 行号当成严格同步。旁置 `.txt` 保存硬件/API、构建类型、相机与有效配置。当前不是完整性能实验系统：尚无自动多轮汇总、轨迹编辑、JSON 预设或持久化相机。不要用 `--smoke` 的变配置过程作性能结论。

## 原理与边界

卡通效果通过光照量化与轮廓强调实现，仍然渲染真实 3D 几何，不是将模型导出为 2D 图片。描边是屏幕空间近似，薄物体、远距离或低内部比例可能出现锯齿/断边，首版未实现抗锯齿。

水面波形及切线参考 [GPU Gems 第一章](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models)。CPU 对应公式用于数值验证，GPU 从同一波参数表接收数据。平面反射基于平均水位，波面通过 UV 扰动近似；水深吸收使用视空间深度差代理，不是真实光线路径积分。岸边泡沫是视觉模型。

这是水面渲染实验，不包含 Navier–Stokes/SPH、液体体积守恒、溅水、刚体耦合或水下相机。相机可以自由穿越几何，进入水下不保证正确结果。PBR/IBL、全局光照、透明排序、模型导入与完整物理求解均未实现。
