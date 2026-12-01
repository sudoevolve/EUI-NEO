# Evolution 长文与三维性能修复

环境：Windows、MSVC Release、GLFW / OpenGL，Intel Arc Graphics，驱动 32.0.101.8826。窗口为 1600×1000，使用内置主题和原始演示数据。

## 原因与修复

- Markdown 滚动：Runtime 原本只移动首屏已构建的节点，ScrollView 未请求重新组合。新增 `composeOnScrollOffsetChange()`，长内容和版本回顾页启用该选项并回写 offset。
- 重复测量：外层 ScrollView 测量会执行页面内容，首次进入可能重复构建 Markdown、生成三维图像。新增 `contentHeight()`，已有高度的容器直接设置滚动范围，内容只组合一次。
- Markdown 缓存：高度估算和视口构建各走一遍排版；计划按每个段落重复计入共享行内布局的大小，导致可缓存的长文被拒绝缓存。统一高度与视口计划，并按实际共享对象计费，保留原有 8 MiB 总预算和 4 MiB 单项限制。
- 字体查找：逐字度量重复解析默认字体路径并访问文件系统。为字体角色加入最多 64 项的路径 LRU，字体配置版本改变时失效；显式字体文件路径仍实时解析。
- 三维 GPU：三套 256 项色表嵌入着色器常量数组，动态索引在本机驱动上产生很高开销。改用同源 RGBA32F 查询缓冲，按相邻样点插值，计入资源预算并恢复第五个纹理单元的状态。

## 测量

临时检查程序调用实际应用的 `app::compose()`，分别记录组合/布局时间，以及 Runtime 更新、UI 渲染和 `glFinish()` 时间，后者不含 present。按总览、长文首屏、重复组合、长文中部、五种三维场景的顺序执行；每种三维场景再连续旋转三帧，每帧 `camera.orbit(.03, .01)`。

前后使用同一窗口大小、400 节文档、40×40 曲面网格和 24³ 体素，未降低分辨率或采样精度。基线是本次修复前含 Evolution Demo 的工作区；不是对两个已发布版本的性能比较。

| 路径 | 修复前 | 修复后 |
| --- | ---: | ---: |
| 首次进入长文，组合/布局 | 7684 ms | 39 ms |
| 长文重复组合/布局 | 1086 ms | 4 ms |
| 长文跳中部，组合/布局 | 1054 ms | 13 ms |
| 首次进入三维曲面，组合/布局 | 3782 ms | 29 ms |
| 曲面旋转，渲染完成 | 280–289 ms | 8–9 ms |
| 空间曲线旋转，渲染完成 | 307–310 ms | 5–6 ms |
| 体绘制旋转，渲染完成 | 153–157 ms | 约 5 ms |

[原始测量](../benchmarks/data/2026-12-01-evolution.json)。这是单机诊断采样，不是帧率保证或统计分位数；首次着色器编译受驱动缓存影响，修复后的这轮采样期间还有构建负载。

## 验证

```powershell
cmake -S . -B build -DEUI_ENABLE_MODULES=ON -DEUI_ENABLE_PLOT=ON -DEUI_BUILD_TEST_FIXTURES=ON
cmake --build build --config Release --target evolution_showcase markdown_viewport markdown_viewport_probe desktop_controls text_metrics_cache text_overflow_layout plot_spatial_runtime_probe --parallel 2
ctest --test-dir build -C Release -R '^(markdown_viewport|markdown_viewport_probe|desktop_controls|text_metrics_cache|text_overflow_layout|plot_spatial_runtime_probe)$' --output-on-failure
```

六项通过。Markdown 检查真实滚轮滚过首屏、文档中部和末尾的完整/裁剪像素一致性；三维检查 CPU/GPU 色表像素、非默认 GL 状态恢复、纹理复用、DPI 和体数据场景切换。字体检查实际 FreeType 度量和更换默认字体后的路径失效。ScrollView 检查内容只组合一次、缩短高度、offset 钳制和恢复自动测量。

本轮只验证 GLFW / OpenGL；Vulkan 三维 CPU 参考路径未在此轮重新验收。
