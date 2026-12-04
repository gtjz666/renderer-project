# 共享测试模型：Stanford Bunny

来源：[Stanford 3D Scanning Repository](https://graphics.stanford.edu/data/3Dscanrep/)，Stanford University Computer Graphics Laboratory。原始包：[bunny.tar.gz](https://graphics.stanford.edu/pub/3Dscanrep/bunny.tar.gz)，使用其中 `bunny/reconstruction/bun_zipper.ply`，35,947 顶点、69,451 三角形。

获取日期：2026-12-04。文件原样保存为 `stanford-bunny.ply`，SHA256：`b1acc63bece78444aa2e15bdcc72371a201279b98c6f5d4b74c993d02f0566fe`。运行时统一居中、缩放到高 3.4 世界单位、重建面积加权法线，不修改原始文件。

原站允许研究用途与免费镜像/再分发，要求注明来源；商业用途或用于销售产品需要另行获得原作者许可。模型不按本项目源码许可重新授权。下载与使用说明以原站为准。构建将本目录连同归属说明复制到程序旁，不需要启动时联网下载。

模型底部包含原始扫描孔洞，不作为密闭液体体积或碰撞真值。当前水面实验用其显示反射、折射和水位关系，尚无流固耦合。
