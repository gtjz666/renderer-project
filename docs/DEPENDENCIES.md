# 首版依赖与归属

共享模型现采用 Stanford Bunny，原始数据、校验与单独的使用条件见 [模型归属](../assets/models/README.md)，不能套用下表软件库许可证。中文界面使用本机系统字体，不将字体打包进仓库。

| 项目 | 锁定版本/提交 | 用途与许可 |
| --- | --- | --- |
| GLFW | 3.4 / `a74efa0d5628b74adc0426af4c5710e287fa7c2c` | 窗口/输入/OpenGL 上下文；zlib/libpng 风格许可 |
| Dear ImGui | v1.91.9b / `f5befd2d29e66809cd1110a152e375a7f1981f06` | 实时参数与监测界面；MIT |
| GLFW 所附 GLAD 生成头 | 上述 GLFW 提交的 `deps/glad/gl.h` | OpenGL 函数加载；保留生成文件内的许可，加载 3.3 核心所需函数及 debug 扩展，运行上下文请求 4.5 |
| GLFW 所附 stb_image_write | 上述 GLFW 提交的 `deps/stb_image_write.h` | PNG 输出；MIT / 公有领域双许可，本项目保留原文 |

获取 URL 和 SHA256 固定在根目录 CMakeLists.txt，下载缓存位于忽略的 `build/`。没有将第三方库实现冒充本人实现。构建将 GLFW/ImGui 许可和生成头/stb 原文放入程序旁 `licenses/`。

编译器和构建工具来自用户的 CLion 安装，不作为源码依赖上传。GCC 运行时 DLL 为本地运行而随构建复制；若后续发布二进制包，需同时整理所用 MinGW/GCC 运行时许可与异常条款。项目自身许可证仍待作者选择。
