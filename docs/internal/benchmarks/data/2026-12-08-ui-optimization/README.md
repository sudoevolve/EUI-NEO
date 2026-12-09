# 2026-12-08 UI 优化前后数据

[完整报告](../../2026-12-08-ui-optimization.md)。

- full-comparison.csv/json：原始基线与最终构建的 140 组配置，每组前后三次；两轮各 420 个进程。
- paired-comparison.csv/json：九个重点场景 × 四种后端 × 三轮 × 前后版本，共 216 个进程；每个进程固定 240 帧，轮次交替运行顺序。
- after-summary.csv/json、after-runs.csv：最终正式矩阵的汇总及 420 次记录，203,357 个测量帧。
- soak.json：优化后四种后端各 60 秒、一千万行随机跳转列表。
- raw.zip：最终矩阵 420 份、配对旧程序 108 份、新程序 108 份、长测 4 份，总计 640 份测试 JSON；包含环境 JSON。
- audit.json：从压缩包重新读取，检查记录数量、帧数组、重新计算 P50/P95/P99、动态字形像素、实际绘制/交互/滚动和 Vulkan GPU 计量空值。
- regression.log：四种后端完整 CTest 输出，以及最终小修改后的相关回归。
- build-manifest.json：基线 commit、前后程序、构建配置和最终源码 SHA256。baseline-build-manifest.json 保留初始基线两种采集器版本的校验信息。
- manifest.json：归档文件 SHA256，不含自身。

比较表中的分位数为三次独立进程分位数的中位数；P95 范围为自然波动范围。CPU ms/帧 = 进程 CPU 秒 × 1000 / 测量帧数，包含驱动线程和采集开销；内存为每次进程峰值的中位数。

所有时间单位 ms；CSV 内存为 MiB。Private Bytes、Working Set、GPU shared/dedicated 分开记账，不直接相加。原始帧顺序为 [compose, update, render_submit, present, work]；内存轨迹为 [elapsed_ms, working_set_bytes, private_bytes, gpu_shared_bytes]。GPU 时间仅 OpenGL 设备查询可用，Vulkan 没有以 CPU 提交替代。

GL vsync 关闭，Vulkan 为 FIFO。复测期间 Vulkan 低负载呈现基线发生变化，交替配对中旧程序也出现约 30 ms P95；因此完整矩阵的跨时间 Vulkan 延迟比例需要谨慎解读。配对测试中仍出现优化后部分 Vulkan 场景延迟上升，报告保留这些结果。

基准会保留逐帧统计，长测内存增长包含记录器、分配器与驱动缓存；一分钟观测不能证明没有泄漏。详见 tests/benchmarks/README.md 的测量边界。
