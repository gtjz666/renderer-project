# 开发环境与当前可用操作

## 当前阶段

仓库包含初始化、设计及模块目录说明。三方向目录位于 `src/rendering/`、`src/stylization/`、`src/simulation/`，共享输入与记录约定位于 `scenes/`、`shaders/`、`experiments/`。这些目录尚无功能代码。没有 `CMakeLists.txt`、预设、锁定依赖、可执行程序或构建 CI；现在不能构建和运行渲染器。

当前用户指定目录是 `C:\Users\qcy_2\Desktop\渲染器`，与最初聊天工作目录 `C:\Users\qcy_2\Documents\ChatGPT\渲染器` 不同。后续在编辑器/Codex 中选择桌面目录作为项目，避免同时维护两个副本。

## Git 操作

```powershell
git clone https://github.com/gtjz666/renderer-project.git
cd renderer-project
git status --short --branch
git remote -v
git diff --check
```

已存在本地目录时直接进入该目录，不要重复克隆。远程地址不包含凭据；认证由本机 Git 凭据管理器处理。网络代理仅为本机设置，不将端口或凭据写进共享配置。

## M1 拟议工具链

Windows x64 优先，具备 C++20 的 MSVC 工具链、CMake、构建工具和支持 OpenGL 4.5 Core 的显卡驱动。编译器、CMake 最低版本、生成器和依赖版本在 M1 实际安装/探测后锁定。路径应支持中文和空格，不能假定用户一定放在纯英文目录。

M1 将新增真实可运行的配置/构建/测试命令，以及调试和 Release 预设。环境探测不等于安装成功；在正式构建前验证工具链、驱动能力和干净检出流程。

## 尚未决定

项目许可证、目标 GPU、具体依赖版本及场景素材。见 [方案讨论项](PROJECT_PLAN.md) 与 [决策记录](decisions/0001-rendering-direction.md)。
