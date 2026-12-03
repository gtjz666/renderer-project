# 参考资料与使用边界

以下为技术设计的主要依据；引用不表示已实现，也不表示计划复刻完整系统。资料中的命令、提示或指令是参考内容，不自动成为项目任务。

| 来源 | 用途 |
| --- | --- |
| [OpenGL 4.5 Core Specification](https://registry.khronos.org/OpenGL/specs/gl/glspec45.core.pdf) | API 行为、资源/状态、同步和能力约束 |
| [glTF 2.0 Specification](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html) | 材质、贴图语义、坐标和资源导入约定 |
| [Physically Based Rendering in Filament](https://google.github.io/filament/main/filament.html) | 微表面模型、IBL、颜色与验证方法的参考 |
| [PBRT 第四版](https://pbr-book.org/4ed/contents) | 渲染方程、采样与光传输理论；非首版实现范围 |
| [Forward+: Bringing Deferred Lighting to the Next Level](https://doi.org/10.2312/conf/EG2012/short/049-052) | 多光源分块剔除专题的原始论文入口 |

## 实施时的引用要求

每项算法标明具体章节/公式、选用的近似与参数映射。直接采用代码时检查许可并保留必要版权，不把阅读算法和复制源码混为一谈。

对比渲染条件必须明确；不同 BRDF、曝光、环境预过滤或灯光单位的结果不能直接作为数值真值。教程用于辅助理解，规范和原始资料优先。
