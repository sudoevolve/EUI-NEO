const cases = [
  {
    id: "signal_binding",
    group: "state",
    api: "Signal · bind",
    zh: {
      title: "播放进度双向绑定",
      desc: "滑块和跳转按钮写入同一个 Signal，进度值决定模拟波形的着色和按钮的选中态。",
      steps: "滑块每次移动 1%，三个按钮分别写入 0%、50% 和 100%。进度命中预设值时，对应按钮高亮。",
      tips: [
        "`ui.state<Player>(\"player\")` 在重组间保留播放位置，初始值为 64%。",
        "滑块通过 `bind()` 双向绑定，按钮通过 `set()` 跳转。组合时调用一次 `get()`，同时计算百分比、波形着色和按钮选中态。",
        "循环中的按钮按值捕获 `target`，让每个按钮记住各自的跳转位置。"
      ]
    },
    en: {
      title: "Two-way playback control",
      desc: "A slider and three seek buttons share one signal with the progress label and waveform.",
      steps: "The slider moves in 1% steps. The buttons jump to 0%, 50% and 100%. Each button highlights when the slider reaches its preset.",
      tips: [
        "`ui.state<Player>(\"player\")` initializes the position at 64% and preserves it across compositions.",
        "The slider reads and writes through `bind()` and the buttons call `set()`. One `get()` during composition supplies the label, bar colors and selected button.",
        "Capture `target` by value so each button in the loop keeps its own destination."
      ]
    },
    shots: [
      { file: "signal_binding", zh: "进度为 64% 时的滑块和波形", en: "Slider and waveform at 64%" }
    ]
  },
  {
    id: "reactive_regions",
    group: "state",
    api: "reactiveContent",
    zh: {
      title: "订单局部重组",
      desc: "商品卡片只订阅自身数量，合计订阅两项。每个区域单独记录组合次数。",
      steps: "固定窗口大小，连续增加两杯拿铁。合计从 42 元变为 90 元，拿铁和合计各重组两次，冷萃的计数不变。",
      tips: [
        "在三个顶层 `stack` 的 `reactiveContent` 回调内读取杯数。如果在外层 `compose` 中读取，同一个 Signal 会触发整页重组。",
        "回调可能在外层 `compose` 返回后再次执行。按值捕获尺寸和页面状态指针，避免引用已经失效的局部变量。",
        "计数器用普通整数记录回调执行次数，避免计数本身触发更新。调整窗口尺寸或切换焦点也可能触发整页重组。"
      ]
    },
    en: {
      title: "Local recomposition",
      desc: "Counters track which product cards and totals rebuild when a quantity changes.",
      steps: "With the window size fixed, add two lattes. The total rises from ¥42 to ¥90. The latte and total each rebuild twice while the cold brew count stays unchanged.",
      tips: [
        "Read quantities inside the `reactiveContent` callbacks on three top-level stacks. Reading the same signal in the outer `compose` would subscribe the entire page.",
        "A callback can run after `compose` returns. Capture dimensions and pointers to page state by value to avoid dangling references.",
        "Plain integer counters track callback runs without triggering updates themselves. Resizing or changing focus may recompose the whole page."
      ]
    },
    shots: [
      { file: "reactive_regions", zh: "加两杯拿铁后，冷萃的组合次数仍为 2", en: "After two extra lattes, the cold brew counter stays at 2" },
      { file: "reactive_regions_before", zh: "初始订单合计 42 元，三个区域各组合了 2 次", en: "Initial order at ¥42 with all three counters at 2" }
    ]
  },
  {
    id: "file_drop",
    group: "desktop",
    api: "onFileDrop",
    zh: {
      title: "文件拖放事件分发",
      desc: "控件按落点接收文件。坐标未知或未命中交互节点时，窗口回调接管整批路径。",
      steps: "把同一批文件分别拖到蓝色区域和标题旁的空白处。系统提供有效坐标时，两次接收方分别显示「拖放区」和「窗口」。",
      tips: [
        "从 `event.paths` 读取总数，只提取前三个名称。应用不会打开文件或显示完整路径。",
        "控件级 `onFileDrop` 接收事件和控件边界，窗口回调只接收事件。控件处理过的文件不会再交给窗口。",
        "交互遮罩即使没有拖放回调，也会挡住下方的拖放区。"
      ]
    },
    en: {
      title: "File drop routing",
      desc: "The window handles a drop if coordinates are missing or no interactive element is hit.",
      steps: "Drop the same files on the blue area and then beside the heading. With reliable coordinates, the receiver changes from the drop zone to the window.",
      tips: [
        "Count all entries in `event.paths` and extract the first three names. The app never opens the files or displays full paths.",
        "A control's `onFileDrop` receives the event and its bounds. The window callback receives only the event and skips drops already handled by a control.",
        "An interactive overlay can block the drop zone even if the overlay has no drop handler."
      ]
    },
    shots: [
      { file: "file_drop", zh: "通过 Windows 拖放消息传入的三个文件名", en: "Three filenames delivered by a Windows drop message" }
    ]
  },
  {
    id: "multi_window",
    group: "desktop",
    api: "openWindow · Signal",
    zh: {
      title: "跨窗口实时预览",
      desc: "编辑器和多个非模态预览窗口共享标题、字号与配色，关闭预览不会丢失设置。",
      steps: "连续点两次「新建预览」，将两个预览窗口调成不同宽度。输入长标题后，两边会按各自宽度截断。清空标题后，两边都显示「未命名」。",
      tips: [
        "用 `openWindow` 提交子窗口的配置和组合函数。`modal(false)` 让主窗口在预览期间仍可编辑。",
        "三个 `Signal` 由应用持有。编辑器通过 `bind()` 修改它们，预览在组合时调用 `get()` 订阅更新。",
        "根据预览窗口自己的 `screen.width` 限制标题宽度，超长部分用 `eui::overflow::Ellipsis` 省略。"
      ]
    },
    en: {
      title: "Multi-window preview",
      desc: "Multiple nonmodal previews share a title, font size and palette with the editor.",
      steps: "Open two previews with the bottom-left button and resize them to different widths. Each truncates a long title to fit its own window. Clearing the title restores the fallback in both.",
      tips: [
        "Pass the window configuration and composition function to `openWindow`. Use `modal(false)` to keep the editor interactive.",
        "Three app-level signals outlive the preview. The editor writes through `bind()` and the preview subscribes with `get()` during composition.",
        "Size the title against the preview's own `screen.width` and use `eui::overflow::Ellipsis` for long text."
      ]
    },
    shots: [
      { file: "multi_window", zh: "主窗口将标题字号调至 48", en: "Editor with the title size set to 48" },
      { file: "multi_window_preview", zh: "子窗口同步显示夜间版海报", en: "Live preview of the night edition" }
    ]
  },
  {
    id: "async_task",
    group: "state",
    api: "async::restart",
    zh: {
      title: "异步任务重启与取消",
      desc: "同一任务键只接收最新请求的结果。取消计算时，图表保留上次成功生成的周报。",
      steps: "首份周报完成后刷新，在计算期间点「重新开始」。请求号递增，旧请求的结果失效。取消最新请求后，图表仍显示首份周报。",
      tips: [
        "在 `onStart` 发起首次请求。后续用同一个任务键调用 `async::restart`，防止过期结果覆盖新数据。",
        "工作线程在每批计算前检查 `token.canceled()`，批次越小，越早有机会响应取消。",
        "图表只在 UI 线程的完成回调里更新。取消成功后不会执行该回调，由取消按钮更新状态文字。"
      ]
    },
    en: {
      title: "Restart and cancel tasks",
      desc: "Only the latest request can update the chart. Canceling it keeps the last report.",
      steps: "After the first report, refresh and then restart the running task. The request number increases and the earlier result expires. Cancel the latest request to keep the original chart.",
      tips: [
        "Start the first request in `onStart`. Reuse the key with `async::restart` so stale results cannot overwrite newer ones.",
        "The worker checks `token.canceled()` before each batch. Smaller batches give it more opportunities to stop.",
        "Only update the chart in the UI-thread completion callback. A successful cancellation skips that callback, so the cancel button sets the status directly."
      ]
    },
    shots: [
      { file: "async_task", zh: "第一份模拟上座率周报", en: "First weekly report with simulated occupancy" },
      { file: "async_task_cancelled", zh: "第二次计算取消后仍显示原来的图表", en: "The original chart remains after canceling the second request" }
    ]
  },
  {
    id: "keyboard_navigation",
    group: "desktop",
    api: "accessibleName · bind",
    zh: {
      title: "表单键盘导航",
      desc: "Tab 按声明顺序移动焦点。控件内置方向键、空格和回车支持，无需全局键盘回调。",
      steps: "按 Tab、→ 将时长从 25 分钟调至 30 分钟，按 Tab、空格关闭提醒，再按 Tab、Enter 提交。用 Shift + Tab 返回滑块修改时长，已提交的摘要保持不变。",
      tips: [
        "滑块和复选框各自用 `bind()` 读写表单字段，分别对应 `Signal<float>` 和 `Signal<bool>`。",
        "用 `accessibleName()` 补充滑块的名称和单位，用 `range(5, 60).step(5)` 设置范围与步长。",
        "用 `get()` 显示实时分钟数，提交时用 `peek()` 生成结果文字。再次拖动滑块时，结果仍显示上次提交的值。"
      ]
    },
    en: {
      title: "Keyboard form navigation",
      desc: "Tab follows declaration order. The slider, checkbox and submit button handle their own keys.",
      steps: "Press Tab, then Right Arrow to change 25 minutes to 30. Press Tab and Space to turn off reminders, then Tab and Enter to apply. Shift + Tab back to the slider and edit the value. The submitted summary stays unchanged.",
      tips: [
        "The slider and checkbox use `bind()` with a `Signal<float>` and a `Signal<bool>` respectively.",
        "Add the slider's name and unit with `accessibleName()`. Set its range and increment with `range(5, 60).step(5)`.",
        "Read the live value with `get()` and take a snapshot with `peek()` on submission. Further changes leave the submitted summary intact."
      ]
    },
    shots: [
      { file: "keyboard_navigation", zh: "已应用 30 分钟并关闭提醒，焦点停在按钮上", en: "30 minutes applied with reminders off and focus on the button" }
    ]
  },
  {
    id: "touch_gestures",
    group: "visual",
    api: "onGesture",
    zh: {
      title: "画布手势与坐标变换",
      desc: "固定画布接收手势，子容器统一变换整组图元。鼠标和触控共用位置、缩放比例与角度。",
      steps: "在画布空白处拖动也能平移明信片。滚轮每增加一个单位，缩放倍率乘以 1.1。初始角度为 −8°，旋转 15° 后为 7°。",
      tips: [
        "将 `onGesture` 绑定在固定画布上，把变换应用到明信片容器。明信片移走后，画布仍可接收操作。",
        "在 `GesturePhase::Update` 累积变化。缩放倍率相乘并限制在 0.4 到 3 之间，旋转角度逐次相加。",
        "`event.rotation` 采用角度，`rotate()` 接收弧度。保留角度用于显示，绘制时再换算。"
      ]
    },
    en: {
      title: "Canvas transforms",
      desc: "Mouse and touch share one transform for a group of shapes on a fixed canvas.",
      steps: "Dragging anywhere on the canvas pans the postcard. Each positive scroll unit multiplies the zoom by 1.1. One 15° turn changes the initial angle from −8° to 7°.",
      tips: [
        "Attach `onGesture` to a fixed canvas and transform the postcard container. The canvas stays available as the postcard moves.",
        "Accumulate changes during `GesturePhase::Update`. Multiply scale factors and clamp the result between 0.4 and 3. Add rotation deltas.",
        "`event.rotation` uses degrees and `rotate()` takes radians. Keep degrees for display and convert when drawing."
      ]
    },
    shots: [
      { file: "touch_gestures", zh: "鼠标和按钮操作后缩放至 121%，旋转至 7°。双指操作尚未在触摸屏上验证。", en: "121% zoom and 7° rotation using the mouse and buttons. Two-finger input has not been tested on a touchscreen." }
    ]
  },
  {
    id: "virtual_masonry",
    group: "visual",
    api: "virtualMasonry",
    zh: {
      title: "虚拟瀑布流",
      desc: "为 1,000 张不等高的卡片计算位置，只构建视口及上下各半屏内的卡片。",
      steps: "初始窗口宽 760，扣除两侧边距后排成三列。窗口加宽到 892 个逻辑单位时，可用宽度达到 820，布局切换到四列。",
      tips: [
        "`itemHeight` 只根据编号和列宽计算高度。布局可能遍历全部 1,000 项，创建图元的工作留给 `item(landscape)`。",
        "`overscanViewports(.5f)` 在上下各多覆盖半个视口，提前构建即将进入画面的卡片。",
        "给每个子节点加上 `item` 回调提供的 ID 前缀，避免不同卡片里的山脊或标题重名。"
      ]
    },
    en: {
      title: "Virtual masonry",
      desc: "Lay out 1,000 cards. Build the visible ones plus half a viewport above and below.",
      steps: "The initial 760-unit window fits three columns. At 892 logical units, the content area reaches 820 units and the layout switches to four columns.",
      tips: [
        "Keep `itemHeight` cheap by deriving height from index and column width. Layout may need every item's position. Leave drawing to `item(landscape)`.",
        "`overscanViewports(.5f)` prepares an extra half viewport of cards above and below the visible area.",
        "Prefix child node IDs with the ID provided by `item` so repeated elements such as ridges and titles stay distinct."
      ]
    },
    shots: [
      { file: "virtual_masonry", zh: "三列瀑布流中的风景卡片与项目序号", en: "Numbered landscape cards in three staggered columns" }
    ]
  },
  {
    id: "menu_bar",
    group: "desktop",
    api: "menuBar · ContextMenuItem",
    zh: {
      title: "级联菜单与命令状态",
      desc: "配色子菜单、字号命令和日期开关共用海报设置。菜单项的标题和可用状态随设置更新。",
      steps: "在「外观」的配色子菜单中选择「紫藤」。连续三次增大字号，从 32 调至上限 44 后，「增大字号」禁用。「视图」里的日期命令随日期显隐切换。",
      tips: [
        "`ContextMenuItem` 的父项持有子项列表，叶子项持有修改海报的回调。回调按值捕获指向页面状态的指针。",
        "每次组合时根据字号更新 `enabled`，根据 `showDate` 切换「隐藏日期」与「显示日期」。",
        "用 `separatorItem()` 隔开「恢复默认」。执行时将页面状态赋为 `Poster{}`，一次还原所有设置。"
      ]
    },
    en: {
      title: "Stateful cascading menus",
      desc: "Poster settings control menu labels, palettes and font size limits.",
      steps: "In the first menu, choose the second palette. Increase the font size three times from 32 to 44 to disable that command. Toggling the date in the last menu changes the command label.",
      tips: [
        "A parent `ContextMenuItem` holds a list of children. Leaf items hold callbacks that capture a pointer to the page state by value.",
        "Derive `enabled` from the current font size and switch the date command's label according to `showDate` during composition.",
        "Use `separatorItem()` to separate the reset command. Assign a fresh `Poster{}` to restore all settings at once."
      ]
    },
    shots: [
      { file: "menu_bar", zh: "展开「外观」中的配色子菜单", en: "Palette submenu open in the appearance menu" },
      { file: "menu_bar_chosen", zh: "切换到紫藤配色后的海报", en: "Poster after selecting the wisteria palette" }
    ]
  },
  {
    id: "dynamic_theme",
    group: "visual",
    api: "theme · mixColor",
    zh: {
      title: "明暗模式与强调色",
      desc: "独立保存明暗模式和强调色。切换模式时保留选色，按新底色重新计算十级色阶。",
      steps: "选中「鸢尾紫」后打开深色模式。前九个色块随卡片底色变化，最后一个色块始终等于强调色 #5E54BC。",
      tips: [
        "把明暗模式和强调色索引保存在两个 `Signal` 中，分别绑定开关和分段选择器。切换模式时可以保留已选颜色。",
        "先取出 `components::theme::light()` 或 `dark()`，再覆盖主色、背景和文字颜色。组件通过 `.theme(theme)` 应用配色，图元直接读取颜色值。",
        "用 `eui::mixColor` 在卡片底色与强调色之间按 10% 到 100% 的比例取色。"
      ]
    },
    en: {
      title: "Color modes and accents",
      desc: "Switch modes to recompute ten swatches while keeping the accent color.",
      steps: "Select the middle accent and turn on dark mode. The first nine swatches change with the card surface. The final swatch stays at #5E54BC.",
      tips: [
        "Bind the switch and segmented control to separate signals for mode and accent. Changing modes then preserves the selected color.",
        "Start with `components::theme::light()` or `dark()` and override the primary, background and text colors. Pass `.theme(theme)` to controls and use the color values directly on primitives.",
        "Use `eui::mixColor` to blend the card surface with the accent in ten steps from 10% to 100%."
      ]
    },
    shots: [
      { file: "dynamic_theme_blue", zh: "深色模式下的钴蓝色阶", en: "Cobalt blue scale in dark mode" },
      { file: "dynamic_theme", zh: "深色模式下的鸢尾紫色阶", en: "Iris purple scale in dark mode" },
      { file: "dynamic_theme_light", zh: "浅色模式下的钴蓝色阶", en: "Cobalt blue scale in light mode" }
    ]
  }
];
