# 桌面交互修复

## 状态色

只设置 `hoverColor` 原本会同时启用默认白色的 pressed 状态。现在未指定的按下色继承悬停色，未指定的悬停色继承最终普通填充色；显式三态颜色保留原有行为。矩形、多边形的绘制与动画调度使用同一套回退规则。

Evolution 百万记录列表的选中行原本固定深紫色，浅色主题文字对比度不足；现按主题 surface 与 primary 混合生成选中、悬停和按下颜色。

## 表格滚动

受控选择每次 compose 都把全部源 key 构造成临时集合。十万行滚动组合耗时约 50–62 ms。源 key 校验索引改为随 identity/revision/key 模式更新，滚动时只校验实际选中项；同一应用测得约 0.7–2.1 ms。

## 屏幕键盘

`requestFocus()` 在 compose 收尾才改变焦点，依赖焦点的键盘内容仍看到旧焦点。后续 `update()` 清掉了重组请求，导致等待新的输入事件。Runtime 现保留焦点重组请求直到下一次 compose，并保持调度活跃。

临时检查程序通过真实 `app::update()` 请求焦点，随后不再注入输入；键盘自动显示，本机一次更新耗时 5.6 ms。原手动逐帧 compose 检查不能单独证明调度正确，新增 lifecycle 回归覆盖无后续事件的路径和稳定后停止组合的行为。

## 折线图

普通展示模式给所有数据点生成横轴标签，密集数据时重叠；同时忽略 `range()`，将负数钳制为零。现在按文字实测宽度避让标签，优先保留可容纳的首尾，所有数据点仍可交互；普通模式也应用指定值域。自定义值域的 Tooltip 显示原值，默认 `[0, 1]` 沿用百分比。未指定标签时，六点默认示例保留 Jan–Jun，其他数量使用 P1 等序号。

## 验证

绘图模块新增统一 `PlotStyle`，二维、极坐标、热力图和三维可分别配置背景、坐标与文字颜色。
Evolution 跟随内置主题调整绘图区及序列对比度。二维 PDF/SVG 改用 `Plot::exportScene()`，
保留当前范围、轴刻度、标题、单位、图例与标注；复合填充避免逐三角形接缝，文字使用 UI 实测宽度。
已使用 Windows PDF 渲染器检查实际导出画面。

实时折线原本每隔 3101 点注入尖峰且索引不变。现改为五个随信号平移的单点脉冲，提供独立开关。
Demo 检查覆盖脉冲数量、位置变化、关闭后无注入、浅色模式复位与采集后的曲线对比度。

`plot_presentation`、`plot_export`、`plot_runtime_probe` 和 `plot_spatial_runtime_probe` 通过，
覆盖导出内容、复合路径、文字宽度、非法参数、深浅主题 GPU 纹理读回与三维相机保留。

GLFW / OpenGL、MSVC Release、Intel Arc Graphics，1600×1000。表格测量使用真实十万行业务对象、已选中的业务 key 和每次 84 逻辑单位的滚动；[原始采样](../benchmarks/data/2026-12-01-desktop-interaction.json)为诊断样本，不是统计分位数或跨平台保证。

```powershell
cmake --build build --config Release --target evolution_showcase state_color_probe datatable_selection linechart_realtime dsl_app_lifecycle_probe accessibility_probe desktop_controls_probe --parallel 2
ctest --test-dir build -C Release -R '^(state_color_probe|datatable_selection|linechart_realtime|dsl_app_lifecycle_probe|accessibility_probe|desktop_controls_probe)$' --output-on-failure
```

状态色检查在深浅主题中注入正常、悬停、按下、释放和移出事件，读取矩形与多边形实际像素；折线图检查正负值映射、不同宽度的标签互不重叠；表格检查选择保留、非法 key 清理和删除源记录后的失效。实际 Demo 另检查了主题选中行、横轴画面和屏幕键盘打开。
