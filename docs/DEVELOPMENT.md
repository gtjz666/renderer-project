# 开发环境与当前可用操作

## 当前阶段

首个赛璐璐/水面演示已实现，使用 CLion 配套 MinGW/CMake/Ninja。已有根目录 CMakeLists.txt、预设、锁定依赖、数值测试、运行脚本与实际 GPU 验证；远程构建 CI 尚未配置。具体操作以 [运行说明](DEMO_GUIDE.md) 为准。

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

## 当前工具链

按用户要求采用 CLion 的 MinGW、CMake 和 Ninja，C++20、OpenGL 4.5 Core，Windows x64。实际验证采用 CLion 2026.3.0.3 的 GCC 15.2.0/CMake 4.4.2；源码要求 CMake 至少 3.24。脚本支持显式指定 CLion 安装目录，不硬编码当前机器路径。

运行 `./tools/build.ps1` 配置、构建并执行 CTest；`./tools/smoke.ps1` 执行实际 GPU 冒烟与截图对照。Debug/Release 可通过参数或预设选择。中文项目目录及中文截图文件名已验证。首轮依赖获取需要网络，后续使用本地构建缓存。

## 尚未决定

项目自身许可证、正式展示场景和深入研究方向仍可讨论。依赖已锁定，实际实验场景使用程序几何；正式实施决策见 [ADR-0004](decisions/0004-toon-water-first-demo.md)。
