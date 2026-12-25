# v0.6.7 与 v0.6.8 候选版性能对照

[逐轮汇总](runs.csv) · [逐帧 JSON 压缩包](raw.zip) · [发布说明](../../../../releases/v0.6.8.md)

本次比较使用 v0.6.7 标签（`6daac64`）与 v0.6.8 候选代码（`d86baa8`）。后续变动限于移除独立示例、版本号和文档。两边均为 Windows x64、Intel Core Ultra 5 125H、Intel Arc Graphics、MSVC 19.52 Release（/O1）、GLFW + OpenGL、1280×720 隐藏窗口。关闭垂直同步，使用相同的内置字体。结果不能直接外推到其他硬件、可见窗口、Vulkan 或 SDL2。

## 如何读数

每组启动三个独立进程，按轮次和场景交替新旧程序的先后顺序。每个进程单独记录首帧，预热 30 帧，再测量 120 帧。共 36 次运行、4,320 个测量帧。

取 JSON 中 `raw_frame_ms` 各行最后一列，即从注入事件到 Present 返回的应用线程耗时。每轮升序排列后取第 114 个值作为 P95，三轮 P95 取中位数。耗时降幅按 `(旧值 - 新值) / 旧值` 计算，最后再四舍五入。该指标不包含屏幕实际显示延迟。CSV 的 CPU 列是进程 CPU 时间除以测量帧数。

| 场景 | 数量 | 额外参数 | 场景说明 |
| --- | ---: | --- | --- |
| `hover` | 10000 | 默认 | 指针沿两个坐标轴连续换目标 |
| `text_dynamic` | 1000 | `--uncached` | 每帧改变文字，预热时读回像素检查变化 |
| `mixed` | 5000 | `--uncached` | 交替绘制 5000 个矩形与 5000 条文字 |
| `virtual` | 10000000 | 默认 | 固定行高 32，滚动时只创建视口及预加载区域的行 |
| `input` | 1000 | 默认 | 在 1000 个背景元素上方输入文字，两版都走整页组合 |
| `markdown` | 1000 | 默认 | 滚动含中英文及代码片段的长文 |

六个场景均逐帧绘制。两版输入结束时字符串均为 160 字节。两个滚动场景每次运行均触发 151 次偏移通知，结束偏移约为 6791.6。Markdown 各轮变化方向不一致，按基本持平处理。

## 复测

使用[基准驱动](../../../../../tests/benchmarks/ui_performance_benchmark.cpp)，开启 `EUI_BUILD_BENCHMARKS`，构建 `ui_performance_benchmark`。以悬停为例，每次运行指定不同的输出文件。

```powershell
./ui_performance_benchmark.exe --hidden --scene hover --count 10000 --width 1280 --height 720 --warmup 30 --frames 120 --seconds 0 --output hover-1.json
```

旧版没有基准目标。在 v0.6.7 临时源码副本中加入同一驱动和 CMake 目标，链接 `eui::neo` 与 `psapi`，使用相同的编译选项和资源。只对旧版驱动做三处兼容调整，框架源码保持标签原样。

- 去掉旧版不存在的 `recomposeRoot` 调用，所测场景都不使用 `input_local`。
- 虚拟列表用旧接口 `onChange(float)` 接收偏移，新版使用 `onPreciseChange(double)`。
- 跳过旧版没有的 `mixedRectInstances` 与 `textBatchUploadBytes` 计数。旧版 JSON 对应字段中的零表示未采集，不能用来比较上传量。
