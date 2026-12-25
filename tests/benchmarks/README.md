# UI 性能基准

这是独立基准目标，不会改变生产渲染器，也不会加入默认 CTest。支持 GLFW/SDL2 × OpenGL/Vulkan；Windows 额外记录进程 CPU、工作集、Private Bytes、GPU Engine 和 GPU Process Memory。

在已初始化编译环境的终端中构建：

```powershell
cmake -S . -B build-perf-glfw-opengl -G Ninja -DCMAKE_BUILD_TYPE=Release -DEUI_BUILD_BENCHMARKS=ON -DEUI_BUILD_APPS=OFF -DEUI_BUILD_USER_APPS=OFF -DEUI_WINDOW_BACKEND=glfw -DEUI_RENDER_BACKEND=opengl
cmake --build build-perf-glfw-opengl --config Release --target ui_performance_benchmark --parallel 4
```

替换后端选项可构建其余三种组合。Visual Studio 多配置生成器的程序位于 `Release/`；Ninja 位于构建目录本身。Windows 批量脚本目前接受 Ninja 布局。

```powershell
# 单场景；窗口保持可见，禁用 GL swap interval。
./build-perf-glfw-opengl/ui_performance_benchmark.exe --scene hover --count 10000 --warmup 30 --frames 120 --seconds 2 --output hover.json
# 禁用叶子保留层资格，强制真实图元重放。
./build-perf-glfw-opengl/ui_performance_benchmark.exe --scene rects --count 10000 --uncached --output rects.json
# 120 Hz 节流，模拟持续输入的负载；长时间观察内存。
./build-perf-glfw-opengl/ui_performance_benchmark.exe --scene virtual_jump --count 10000000 --pace 120 --seconds 120 --output soak.json
# 完整矩阵，依次启动，三轮旋转后端顺序；可用 -Resume 接续。
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/run_ui_performance.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/summarize_ui_performance.ps1
```

在 PowerShell 中传数组参数，推荐 `& ./scripts/run_ui_performance.ps1 -BuildDirs @('build-perf-glfw-opengl', 'build-perf-glfw-vulkan')`；若系统禁用脚本，可在当前 PowerShell 进程使用 `Set-ExecutionPolicy -Scope Process Bypass`。不需要更改系统级策略。

可用 `-IncludeDiagnostics -Only hover_instant` 运行即时颜色切换诊断。动态文本在 schema 3 中逐帧更新 dirty key，OpenGL 预热阶段还检查 A/B 字形的像素确实改变；该检查不进入正式计时。

场景：`rects`、`polygon`、`text`、`text_color`、`text_dynamic`、`mixed`、`grouped`、`recompose`、`idle`、`hover`、`click`、`virtual`、`virtual_jump`、`list`、`markdown`、`drag`、`input`。矩阵共 35 组工作负载，包含 1,000/10,000/50,000 图元、1,000/5,000/10,000 文本、1,000/100,000/10,000,000 行，以及 1280×720/1920×1080。

测量约定：

- 每个实例独立进程；冷组合和首帧单独记录，首帧之后预热 30 帧。采样必须同时满足最少帧数和最短墙钟时间。
- `work_ms` 包含注入队列、Runtime 更新、按需重组及同步更新、渲染提交和 Present；不包含事件泵、性能计数器读取、JSON 序列化、节流睡眠及 GPU query 回收。它是应用线程完成一轮工作的时间，不是显示器实际出光延迟。
- 所有场景使用固定 1/120 秒模拟步长，输入按处理帧注入，便于重复相同工作负载；无限速测试不表示事件以真实 120 Hz 到达。`hover` 保留默认平滑状态颜色，`transition(0)` 不会关闭该平滑。`hover_instant` 是改变视觉行为的诊断对照，不能把差异直接承诺为等价优化收益。
- `update_ms` 包含重组后的零时间同步更新；与 `dsl_app_impl` 保持同帧重组后再同步的行为。强制重组压力场景也经过这一步。`compose_ms` 包含 DSL 构建和布局。
- `rects/text/polygon/mixed/grouped` 强制每帧完整重绘。默认保留层正常工作；`--uncached` 为每个合成叶子设置固定 dirty key，使其失去静态保留层及静态更新捷径资格。这代表动态/不可缓存内容的压力上界，与默认缓存场景分别标注，不能将差异全部归因于 GPU 绘制。
- `mixed/grouped` 是合成批处理诊断，文字密度随数量上升并可能重叠。分组会改变绘制顺序，实际界面只有在不改变遮挡和混合语义时才可采用。
- 交互直接注入框架输入队列，走实际命中、回调、状态和绘制流程。未覆盖 OS 输入投递、真实手指/鼠标硬件延迟、IME 或显示出光。脚本验证点击、滚动、输入和拖动确实改变状态。
- `--pace` 使用基准自己的 `std::this_thread::sleep_until`，目标频率不保证达到；它不代表应用自身 FramePacing 的输出上限。
- `idle` 目标每秒调用 120 次 Runtime 更新，是轮询基准；真实应用的事件等待可进一步降低空闲 CPU。因此不能把其占用直接称为应用静置功耗。
- OpenGL 使用异步 `GL_TIME_ELAPSED`，范围为 Runtime 渲染，包含队列空洞和驱动调度影响，不包含 Present。最多 16 个查询在途，结果按可用性回收。Vulkan 基准构建在图形队列支持时间戳时记录命令缓冲起止时间，在下一帧 fence 完成后读回，按设备有效位和周期换算。首个样本可能来自预热，最后一帧的结果未读回。无可用样本时 `gpu_render_ms` 为 null。
- Schema 4 的 `vulkan_fence_wait_ms`、`vulkan_acquire_ms`、`vulkan_submit_ms`、`vulkan_queue_present_ms` 分别统计四个 API 调用的墙钟耗时，仅包含绘制帧。它们已计入工作时间，各阶段 P95 不可相加。
- `text_vertices_per_frame` 统计源字形顶点，`mixed_rects_per_frame` 统计进入同一实例流的矩形。每个标准字形和混排矩形各占 80 字节。`text_batch_upload_bytes_per_frame` 包含两者，不含图集和独立形状缓冲。

### 后续优化回归

构建时启用基准和测试，生成 `ui_performance_benchmark` 与 `runtime_optimization_probe`。在仓库根目录运行

```powershell
./scripts/run_ui_performance.ps1 -OptimizationCheck -BuildDirs build-pr130-fix-glfw-opengl,build-pr130-fix-glfw-vulkan,build-pr130-fix-sdl2-opengl,build-pr130-fix-sdl2-vulkan -OutputDir build/followup -Repeats 1 -Frames 60 -Seconds 0
```

脚本先运行绘制探针，再执行 input、input_local、mixed、text、virtual_jump。input_local 在独立顶层容器中重建输入框，保留背景，和 input 使用相同的输入注入与重绘条件。门禁检查输入到达、绘制、合批、上传量和 Vulkan 计时覆盖。墙钟时间由机器、驱动及呈现模式影响，单轮结果仅用于诊断。
- GPU 利用率每约 500 ms 取样，匹配当前 PID 后取最忙引擎；不是所有引擎简单相加，也不是整机 GPU 百分比。没有有效计数器时为 `null`，不补零。GPU 内存是驱动记账值；集成 GPU 主要使用共享内存。
- CPU 为 `GetProcessTimes` 增量，`cpu_one_core_percent` 的 100% 是一个逻辑处理器等效占用；`cpu_machine_percent` 再除以逻辑处理器数。它含驱动线程和计数器采集开销，不含初始化/预热。
- CPU 区间到测量末尾 GPU drain 为止，最终一次遥测在区间外。CPU/GPU 确有重叠，不能把渲染提交时间与 GPU 时间直接相加。
- GL swap interval=0；Vulkan 使用构建配置的 Present 模式，默认 FIFO。低负载 Vulkan 墙钟帧时间可能主要来自显示同步等待，不能直接据此判断 GPU 更慢。
- Private Bytes 是进程私有提交量，工作集是驻留物理内存；不能相加。GPU 共享内存也不能简单加到进程内存，可能存在重复记账。
- 原始帧为 `[compose, update, render_submit, present, work]`，均为 ms。内存轨迹为 `[elapsed_ms, working_set_bytes, private_bytes, gpu_shared_bytes]`；最后一个 `-1` 代表不可用。轨迹包括基准记录容器和驱动分配，短时增长不能单独证明泄漏。
- 汇总表对每个独立进程先计算分位数，再取三轮分位数的中位数；保留每轮 P95 范围，不把它当作置信区间。原始 CSV/JSON 仍可重新聚合。

完整实测、限制与优化优先级见 [2026-12-08 报告](../../docs/internal/benchmarks/2026-12-08-ui-performance.md)。

优化后的实测对照见 [优化报告](../../docs/internal/benchmarks/2026-12-08-ui-optimization.md)。保留旧程序后，使用 `scripts/run_ui_performance_paired.ps1` 固定相同帧数并交替执行前后版本；使用 `scripts/compare_ui_performance.ps1 -BeforeDir <旧记录目录> -AfterDir <新记录目录> -OutputDir <对照目录>` 生成 CSV/JSON。配对脚本默认读取 `build/perf-before/<窗口-渲染>/ui_performance_benchmark.exe` 与当前四个构建目录，可通过 `-BeforeRoot`、`-AfterBuildPrefix` 调整。
