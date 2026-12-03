# renderer-project

面向游戏图形学与渲染岗位的个人作品集项目：拟开发一个可交互的实时 PBR 渲染器，以可复现的画面、渲染过程可视化和性能分析证明实现质量。

**当前阶段：项目初始化完成；技术方案待讨论。尚无渲染代码、可执行程序或性能结果。**

仓库：[gtjz666/renderer-project](https://github.com/gtjz666/renderer-project)。

## 项目方向（提案）

- C++20、OpenGL 4.5 Core、CMake；Windows 优先。
- 自己实现渲染流程、PBR 着色、阴影、IBL 和诊断视图；使用库处理窗口、数学、界面和文件解析。
- 以材质实验室、完整游戏风格场景、多光源压力场景构成展示闭环。
- 基础管线稳定后，选择 Forward+ 多光源剔除作为一个深入研究方向，提供正确性和 GPU 耗时对照。

上述是建议路线，尚未批准；不据此自动开始实现。项目价值来自算法理解、画面正确性、工程可复现性和性能证据，功能数量不是验收标准。

## 文档入口

| 文档 | 内容 |
| --- | --- |
| [整体方案](docs/PROJECT_PLAN.md) | 定位、技术路线比较、场景设计、讨论事项 |
| [技术设计](docs/TECHNICAL_DESIGN.md) | 模块边界、帧流程、坐标与颜色约定 |
| [路线与验收](docs/ROADMAP.md) | 每阶段交付物与退出条件 |
| [验证与性能](docs/VALIDATION.md) | 图像验证、计时规则、结果记录 |
| [开发环境](docs/DEVELOPMENT.md) | 当前可用操作与后续构建计划 |
| [参考资料](docs/REFERENCES.md) | 规范、算法资料与引用规则 |
| [决策记录](docs/decisions/0001-rendering-direction.md) | 仍待讨论的技术选择 |
| [协作规则](AGENTS.md) | 后续代理工作的范围与约定 |
| [贡献约定](CONTRIBUTING.md) | 分支、提交、审查与文档维护 |
| [变更记录](CHANGELOG.md) | 已发生的变更 |

## 当前目录

```text
.agent/                  代理协作说明
.github/                 Issue 与 Pull Request 模板
assets/                  素材引入约定（目前无模型或贴图）
docs/                    方案、验证规则、决策记录
AGENTS.md                仓库级代理指令
```

`src/`、`shaders/`、`tests/` 和 CMake 构建文件在实现阶段按实际需求创建。当前不提供无法运行的构建命令，也不宣称 CI 已通过。

## 授权与第三方内容

项目开源许可证尚待作者决定，当前未授予额外开源许可。第三方库和素材保留各自许可；引入前记录来源与再分发条件，参见 [素材约定](assets/README.md)。
