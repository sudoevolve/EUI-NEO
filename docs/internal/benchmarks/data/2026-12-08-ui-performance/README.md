# 2026-12-08 桌面 UI 性能数据

[完整报告](../../2026-12-08-ui-performance.md)。

- `summary.csv/json`：140 组配置，每组三次进程分位数的中位数；保留每轮 P95 范围。
- `runs.csv`：420 次短测试，共 137,017 帧。
- `diagnostics/`：空界面与即时状态颜色，24 次进程 / 8 组汇总。
- `soak.csv`：四种后端组合各 60 秒虚拟列表随机跳转；频率为实际完成帧数 / 墙钟时长。
- `raw.zip`：`ui-performance-v2/`（420 份正式记录与环境）、`ui-performance-diagnostics/`（24 份诊断与环境）、`ui-performance-soak/`（4 份长测）。总计 448 份测试记录；开发预采样和被替换的动态文本记录不在压缩包内。
- `build-manifest.json`：源码基线、基准源码与可执行文件 SHA256。schema 2 只用于非动态文本主矩阵；动态文本、诊断、长测使用 schema 3。
- `regression.log`：四种组合的 12 项回归检查。
- `audit.json`：原始归档的结构、数量与关键语义检查。
- `manifest.json`：交付文件的 SHA256，不包含自身。

时间单位为 ms，内存原始值为 bytes，CSV 内存列为 MiB。Private Bytes、Working Set 和 GPU shared/dedicated 分开解读，不能简单相加。GPU 时间仅 OpenGL 有；Windows GPU Engine 是当前进程最忙引擎的低频诊断采样。原始帧为 `[compose, update, render_submit, present, work]`；内存轨迹为 `[elapsed_ms, working_set_bytes, private_bytes, gpu_shared_bytes]`。

动态文本的 schema 3 会更新内容 dirty key，OpenGL 预热中校验 A/B 字形像素确实变化。schema 3 不将最后一个很短的间隔计入 GPU Engine 均值。固定模拟时间步长为 1/120 秒；无限速测试的事件是按处理帧注入，不代表实际 120 Hz 硬件输入。长测设置目标 120 Hz，实际频率保存在 soak.csv。
