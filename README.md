# renderer-project

面向游戏图形学与渲染岗位的个人作品集项目：以一个特定 3D 场景为主体，研究实时渲染效果、游戏画面风格算法和物理仿真，共享摄像机、画质设置、性能监测和可复现实验工具。

**当前阶段：独立功能展厅可运行。** 默认中文，可切换 English；模型基准、赛璐璐、水面各自独立展示，共用 Stanford Bunny 和摄像机。右下角持续显示导航操作。已在 CLion 配套工具链与 RTX 4080 Laptop GPU 上验证。完整 PBR、IBL、通用模型导入与流体求解尚未实现。

![模型基准与中文界面](docs/media/gallery-model-zh.png)

## 运行

在 CLion 中打开根目录，选择其 MinGW 工具链，加载 CMake，构建并运行 `renderer_lab`。也可双击 `Run-Renderer.cmd`；首次缺少程序时会调用本机 CLion 工具链构建，首次依赖获取需要网络。

```powershell
./tools/build.ps1
./build/clion-release/renderer_lab.exe
```

按住鼠标右键后，移动鼠标控制朝向、WASD 漫游、Q/E 升降、Shift 加速；释放右键或 Esc 后操作左侧面板。左上方选择功能与语言，右下角有常驻操作提示。详细命令见 [运行说明](docs/DEMO_GUIDE.md)。

仓库：[gtjz666/renderer-project](https://github.com/gtjz666/renderer-project)。

## 已明确的三个方向

| 方向 | 内容 | 当前状态 |
| --- | --- | --- |
| 特定场景的渲染效果 | 光照、材质、阴影、雾等视觉效果 | 已有 Blinn–Phong 对照、方向光 PCF 阴影；PBR/IBL 待实施 |
| 游戏画面风格算法 | 风格化着色、轮廓、颜色表达 | 已实现分段光照和深度/法线描边 |
| 物理/水面实验 | 动态模型与成像 | 已实现 Gerstner 风格解析波浪和水面成像；尚无流体/碰撞求解 |

三个方向共用同一程序，不各自搭建引擎。候选算法按可运行、可解释、可验证的原则逐项推进。

## 共享基础与技术提案

- C++20、OpenGL 4.5 Core、CMake；Windows 优先。
- 自己实现渲染流程、PBR 着色、阴影、IBL 和诊断视图；使用库处理窗口、数学、界面和文件解析。
- 以材质实验室、完整游戏风格场景、多光源压力场景构成展示闭环。
- 以可控制的透视摄像机作为观察主体：鼠标控制朝向，WASD 沿摄像机当前前后左右方向自由漫游。
- 从最小运行阶段加入 FPS、帧时间曲线和 CPU/GPU 计时，随渲染 pass 增加分项统计。
- 提供低/中/高与自定义画质、算法 A/B 切换、固定相机巡航和结果导出；场景负载与画质分别控制。
- 基础管线稳定后按测量结果选择深入专题，Forward+ 是候选，不再作为三条方向中的唯一主线。

以上部分条目是长线计划。当前具体实现和局限以 [运行说明](docs/DEMO_GUIDE.md) 为准；不将规划列表等同已实现功能。

## 文档入口

| 文档 | 内容 |
| --- | --- |
| [首个演示与算法](docs/DEMO_GUIDE.md) | 真实构建命令、控制、算法及局限 |
| [验证记录](experiments/gallery-validation.md) | 独立页面、模型和双语验证 |
| [整体方案](docs/PROJECT_PLAN.md) | 定位、技术路线比较、场景设计、讨论事项 |
| [三方向范围决策](docs/decisions/0003-three-track-laboratory.md) | 已确认范围、候选算法与本轮初始化边界 |
| [技术设计](docs/TECHNICAL_DESIGN.md) | 模块边界、帧流程、坐标与颜色约定 |
| [场景与画质实验](docs/SCENE_EXPERIMENTS.md) | 游戏场景提案、画质菜单、性能面板和算法对照 |
| [路线与验收](docs/ROADMAP.md) | 每阶段交付物与退出条件 |
| [验证与性能](docs/VALIDATION.md) | 图像验证、计时规则、结果记录 |
| [开发环境](docs/DEVELOPMENT.md) | 当前可用操作与后续构建计划 |
| [参考资料](docs/REFERENCES.md) | 规范、算法资料与引用规则 |
| [决策记录](docs/decisions/0001-rendering-direction.md) | 仍待讨论的技术选择 |
| [场景驱动需求](docs/decisions/0002-scene-quality-performance.md) | 新增需求、实施提案与授权边界 |
| [协作规则](AGENTS.md) | 后续代理工作的范围与约定 |
| [贡献约定](CONTRIBUTING.md) | 分支、提交、审查与文档维护 |
| [变更记录](CHANGELOG.md) | 已发生的变更 |

## 当前目录

```text
.agent/                  代理协作说明
.github/                 Issue 与 Pull Request 模板
assets/                  素材引入约定（目前无模型或贴图）
experiments/             三类实验的记录与复现规范
scenes/                  共享主场景与验证场景约定
shaders/                 场景、水面、描边及公共着色器
src/
  rendering/             渲染效果模块边界
  stylization/           风格化模块边界
  simulation/            物理仿真模块边界
docs/                    方案、验证规则、决策记录
AGENTS.md                仓库级代理指令
```

已加入 CMake 构建、锁定依赖、测试和启动脚本；构建产物仍被忽略。尚未配置构建 CI，不宣称远程 CI 已通过。第三方依赖及许可证见 [依赖记录](docs/DEPENDENCIES.md)。

## 授权与第三方内容

项目开源许可证尚待作者决定，当前未授予额外开源许可。第三方库和素材保留各自许可；引入前记录来源与再分发条件，参见 [素材约定](assets/README.md)。
