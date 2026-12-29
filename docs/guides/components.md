# 组件

`components/` 里的控件由原生 DSL 节点组合而成。事件分发、布局、动画和渲染缓存共用窗口的 Runtime。完整页面可参考 [eui_demo](../../examples/eui_demo.cpp) 和 [Gallery](../../apps/gallery/app.cpp)。

## 组件什么时候生成

多数复合组件支持自动构建。下例的两个按钮在各自语句结束时依次生成。

```cpp
components::button(ui, "save").text("保存").size(120, 36);
components::button(ui, "close").text("关闭").size(120, 36);
```

对支持自动构建的组件，`.build()` 立即生成节点，`.cancel()` 放弃本次声明。

```cpp
auto button = components::button(ui, "submit");
button.text("提交").size(120, 36);
if (canSubmit) button.build();
else button.cancel();
```

命名构建器通常在离开作用域时生成，多个局部对象按声明的逆序析构。若需要固定排列顺序、立即查询节点或在局部数据销毁前执行内容回调，请在原容器内调用 `.build()`。复制构建器会共享完成标记，任一副本构建或取消后都不会再次生成节点。只有最后一个副本有机会自动构建，异常展开期间和组合帧结束后会跳过自动构建。不要跨组合保存构建器。

`ui.row(...)`、`ui.text(...)` 等原生工厂立即创建节点。`components::text`、`label`、`image` 和 `panel` 直接返回原生构建器，不能用 `.cancel()` 撤销。`components::layoutDebugOverlay(...)` 会直接声明覆盖层，与 F12 布局检查器相互独立。

## 从 Gallery 复制示例

Gallery 在窗口配置里显式开启了 `.layoutInspector(true)`。点击顶部 **Inspect / Copy C++** 或按 **F12**，再单击想使用的组件。应用自行创建的主窗口和子窗口都默认关闭检查器。

- **Starter** 复制可放入 `compose(eui::Ui& ui, ...)` 的基础声明。项目需包含 `eui_neo.h`，重复使用时请改成唯一的 ID。轮播图需要自行提供图片。
- **Copy C++** 复制 Gallery 原始组件声明，首行标有文件名和行号。页面变量、回调、资源和辅助函数需要按项目补齐。
- 若按钮为灰色，可用 **Parent** 选中外层示例。内部绘制节点并非都有独立示例。选取和边距读法见[布局调试器](layout.md#布局调试器)。

## 引入

`components::text(...)` 返回同一个 TextBuilder，支持 `.overflow(eui::overflow::Ellipsis)`、`.maxLines(n)` 与 `.wrap()`；overflow 也可设为 `Visible` 或 `Clip`，传入 `TextStyle` 时会保留这些设置。用法见 [Text DSL](dsl.md#text-dsl)。

按钮、下拉框、菜单及表格的标签默认使用单行尾部省略，避免长内容侵入相邻控件或列；原文和已有可访问名称保持完整。

桌面设置页组合方式见[桌面表单、菜单与数据选择](desktop-ui.md)，包括统一布局接口、Form、逻辑窗口尺寸、Slider 范围、表格选择和 MenuBar。

通常只需要包含聚合头：

```cpp
#include "eui_neo.h"
```

这个头当前导出：

| 组件 | 用途 |
| --- | --- |
| `button` | 按钮，支持文字、图标、主题、禁用、右键回调 |
| `checkbox` | 受控复选框 |
| `radio` | 受控单选项 |
| `toggleSwitch` | 受控开关 |
| `progress` | 进度条，`value` 范围是 `0.0f - 1.0f` |
| `slider` | 滑块，默认 0..1，支持 range/step 业务范围 |
| `input` | 文本输入框，支持单行/多行、选择、剪贴板快捷键 |
| `segmented` | 分段选择 |
| `stepper` | 受控数字步进器，支持不同进制和位数 |
| `tabs` | 标签页切换 |
| [`navbar`](#navbar) | 侧栏导航，支持紧凑模式和按业务值选择 |
| `scroll` | Runtime 滚动条 |
| `scrollView` | 自动测量内容高度的滚动容器 |
| `virtualList` | 固定行高虚拟列表 |
| [`virtualMasonry`](#virtualmasonry) | 多列不等高卡片，按视口和预取范围生成节点 |
| `markdown` | MD4C Markdown 显示组件 |
| `dropdown` | 下拉选择 |
| `datePicker` | dialog 式日期选择器，受控 `open/date` |
| `timePicker` | dialog 式时间选择器，受控 `open/time` |
| `colorPicker` | dialog 式颜色选择器，受控 `open/value` |
| `dataTable` | 类型化虚拟表格、排序筛选、列宽调整与行选择 |
| `form` | 标签与控件对齐的表单行、整行内容和操作区 |
| `dialog` | 模态对话框 |
| `sidebar` | 右侧抽屉式侧边栏容器 |
| `toast` | 右下角提示，支持自动消失 |
| `tooltip` | 轻量提示浮层，支持文本内容和圆润指针 |
| `contextMenu` | 右键菜单 |
| `menuBar` | 客户区菜单栏、级联菜单和键盘导航 |
| `carousel` | 视差重叠轮播，支持拖拽、滚轮和指示点切换 |
| `lineChart` | 折线图 |
| `barChart` | 柱状图 |
| `pieChart` | 饼图 |
| `mouseArea` | 透明输入热区，封装点击、hover、拖拽、滚轮和右键 |
| `panel` | 套用主题的 `RectBuilder` |
| `card` | 带背景、边框、阴影和内容 inset 的卡片容器 |
| `layoutDebugOverlay` | 显式绘制 frame / padding / content 边界的布局调试覆盖层 |
| `text` | 套用主题文本色的 `TextBuilder` |
| `label` | 默认垂直居中的主题文本，适合表单与控件标签 |
| `image` | 套用主题图片样式的 `ImageBuilder` |
| `theme` | 颜色和视觉 token 辅助函数 |
| `workshop::neumorphicButton` | 工坊拟态按钮，高定视觉组件示例 |
| `workshop::heartSwitch` | 工坊爱心开关，内联 SVG 图标与庆祝动画 |
| `workshop::tiltCard` | 工坊鼠标跟随倾斜卡片 |
| [`workshop::cardSlider`](#workshop) | 图文卡片轮播，支持自动切换及倾斜效果 |

## API 标准

组件、示例和公开文档遵循以下命名规则。

状态归属、受控组件、`ui.state<T>`、Runtime state binding 和 `Signal<T>` 双向绑定见 [状态模型](state.md)。

标准组件入口：

| 类型 | 标准入口 |
| --- | --- |
| 表格 | `dataTable` |
| 图表 | `lineChart`、`barChart`、`pieChart` |
| Picker | `datePicker`、`timePicker`、`colorPicker` |
| 复合控件 | `toggleSwitch`、`scrollView`、`virtualList`、`virtualMasonry`、`navbar`、`mouseArea`、`contextMenu` |
| 文本包装 | `text`、`label` |

命名规则：

- 组件工厂统一使用 lowerCamelCase。
- 多词入口按单词边界驼峰，例如 `dataTable`、`toggleSwitch`、`scrollView`、`datePicker`、`lineChart`。
- Builder 方法使用 lowerCamelCase，状态名使用业务名词，事件名使用 `onXxx`。
- 文档、README、gallery 和新测试只写标准名称。

组件公共属性标准：

| 类别 | 标准属性 | 适用范围 |
| --- | --- | --- |
| 身份 | 构造参数 `id` | 所有组件都必须传入稳定 id，内部子节点使用 `id + ".name"` |
| 尺寸 | `size(width, height)` | 有明确外框的控件、容器、图表、弹层 |
| 内容 | `text(...)`、`title(...)`、`message(...)`、`content(...)` | 文本、弹层、容器和组合组件按语义选择一种 |
| 受控值 | `value(...)`、`checked(...)`、`selected(...)`、`index(...)`、`open(...)`、`visible(...)` | 业务状态由页面持有，组件只回调 next value |
| 变更事件 | `onChange(...)`、`onOpenChange(...)`、`onDismiss(...)`、`onAutoDismiss(...)` | 值变化统一用 `onChange`，`open` 统一用 `onOpenChange`，`visible` 反馈可用 dismiss 事件 |
| 可用状态 | `disabled(bool)` | 可交互组件应支持禁用态，禁用后不触发业务回调 |
| 视觉 | `theme(tokens)`、`style(style)`、`transition(...)` | `theme` 按主题重建样式，`style` 完整覆盖样式，动画走 `transition` |
| 布局 | `x/y/position`、`margin`、`flexGrow/flexShrink`、`ignoreLayout` | 普通复合组件的根节点；Row/Column 内优先交给布局计算 |
| 层级 | `zIndex(value)` | 普通复合组件及弹层；Dropdown 的弹层另有 `popupZIndex` |
| 弹层定位 | `anchor(...)`、`screen(width, height)` | tooltip、dialog/picker 等屏幕级弹层，具体以组件 API 为准 |

`Signal<T>` 在组合时订阅更新，交互时先写回值，再调用观察回调。普通值使用 `.bind(signal)`，弹层开关用 `.bindOpen(signal)`，Toast 可见性用 `.bindVisible(signal)`，表格选中键用 `.bindSelection(signal)`。若需在写入前校验或拒绝新值，使用显式受控属性和回调。

上表为组件公共属性的设计规范，不代表每个组件均支持全部属性；各组件支持的方法以对应小节和头文件声明为准。

组件文档覆盖标准：

| 组件 | 用途 | 核心参数 | 状态归属 | 示例 |
| --- | --- | --- | --- | --- |
| `button` | 触发命令 | `text`、`icon`、`theme`、`disabled`、`onClick` | 页面处理回调副作用 | 本文、gallery |
| `checkbox` | 布尔选择 | `checked`、`bind`、`text`、`onChange` | 页面持有 `checked` | 本文、gallery |
| `radio` | 单选项 | `selected`、`bind`、`text`、`onChange` | 页面持有选中项 | 本文、gallery |
| `toggleSwitch` | 开关 | `checked`、`bind`、`text`、`onChange` | 页面持有 `checked` | 本文、gallery |
| `progress` | 只读进度 | `value`、`theme`、`transition` | 页面持有 `value` | 本文、gallery |
| `slider` | 连续或离散数值选择 | `value`、`bind`、`range`、`step`、`onChange` | 页面持有业务值 | 本文、gallery |
| `input` | 文本输入 | `value`、`bind`、`placeholder`、`multiline`、`password`、`onChange` | 页面持有文本，组件交互态走 `ui.state` | 本文、gallery |
| `segmented` | 分段选择 | `items`、`selected`、`bind`、`onChange` | 页面持有 index | 本文、gallery |
| `stepper` | 数字步进 | `value`、`bind`、`step`、`min/max`、`base`、`onChange` | 页面持有数值 | 本文、gallery |
| `tabs` | 标签切换 | `items`、`selected`、`bind`、`onChange` | 页面持有 index | 本文、gallery |
| `navbar` | 侧栏导航 | `items`、`selected`、`onChange`、`compact`、`brand`、`footer` | 页面持有当前业务值 | [Gallery](../../apps/gallery/app.cpp) |
| `scroll` | Runtime 滚动条 | `scrollStateId`、`offset`、`viewport`、`content` | Runtime 管理滚动状态，页面可同步 offset | 本文 |
| `scrollView` | 自动测量滚动容器 | `size`、`offset`、`content`、`contentKey`、`onChange` | Runtime 管理滚动状态，组件可缓存稳定内容高度 | 本文、gallery |
| `virtualList` | 固定行高虚拟列表 | `size`、`itemCount`、`rowHeight`、`offset`、`overscanViewports`、`row`、`onChange` | Runtime 管理滚动状态，页面持有 offset；组件只 compose 可见 slot | 本文、gallery |
| `virtualMasonry` | 不等高卡片 | `columns`、`itemCount`、`itemHeight`、`item`、`bind`、`overscanViewports` | 页面保存偏移和卡片数据 | [瀑布流](#virtualmasonry) |
| `markdown` | Markdown 显示 | `markdown`、`width`、`theme`、`style` | 无业务状态，解析和行内布局按 source / 样式缓存 | 本文、markdown_viewer |
| `dropdown` | 下拉选择 | `items`、`selected`、`bind`、`defaultOpen`、`open`、`bindOpen`、`onChange`、`onOpenChange` | selected 可受控；未提供 `onOpenChange` 时组件保留 open 状态 | 本文、gallery |
| `datePicker` | 日期选择 | `open`、`date`、`screen`、`onChange`、`onOpenChange` | 页面持有 open/date，组件 draft 走 `ui.state` | 本文、gallery |
| `timePicker` | 时间选择 | `open`、`time`、`minuteStep`、`screen`、`onChange`、`onOpenChange` | 页面持有 open/time，组件 draft 走 `ui.state` | 本文、gallery |
| `colorPicker` | 颜色选择 | `open`、`value`、`colors`、`screen`、`onChange`、`onOpenChange` | 页面持有 open/value，组件 draft 走 `ui.state` | 本文、gallery |
| `dataTable` | 类型化虚拟表格与行选择 | `columns`、`data`、`filter`、`sort`、`columnWidths`、`rowKey`、`selectionMode`、`bindSelection` | 页面持有数据；已启用的选择可内部保存或受控绑定 | 本文、data_tools_viewer |
| `form` | 表单行布局 | `width`、`labelWidth`、`controlHeight`、`row`、`fullRow`、`actions` | 控件业务值由页面持有 | [桌面指南](desktop-ui.md) |
| `menuBar` | 客户区菜单栏 | `screen`、`menus`、`height`、`onSelect` | 组件保存展开路径，页面执行菜单动作 | [桌面指南](desktop-ui.md) |
| `dialog` | 模态确认 | `open`、`screen`、`title`、`message`、`onOpenChange`、回调 | 页面持有 open | 本文、gallery |
| `sidebar` | 抽屉容器 | `open`、`size`、`drawerWidth`、`title`、`onOpenChange`、`content` | 页面持有 open，内部内容由页面声明 | 本文、gallery |
| `toast` | 临时反馈 | `visible`、`screen`、`title`、`message`、`duration` | 页面持有 visible | 本文、gallery |
| `tooltip` | 提示浮层 | `anchor`、`value`、`source`、`bounds` | 无业务状态，可绑定 hover 透明度 | 本文、图表内部使用 |
| `contextMenu` | 右键菜单 | `open`、`position`、`items`、`onSelect`、`onSelectPath`、`onOpenChange` | 页面持有 open/position，组件持有子菜单路径 | 本文、gallery |
| `carousel` | 轮播展示 | `items`、`index`、`onChange` | 页面持有 index，拖拽动画态走 `ui.state` | 本文、gallery |
| `lineChart` | 展示与实时曲线 | `values`、`data`、`range`、`visibleRange` | 页面持有数据 | 本文、data_tools_viewer |
| `barChart` | 柱状图 | `values`、`labels`、`colors`、`title` | 页面持有数据 | 本文、gallery |
| `pieChart` | 饼图 | `values`、`labels`、`colors`、`title` | 页面持有数据，过渡动画态走 `ui.state` | 本文、gallery |
| `mouseArea` | 输入热区 | `size`、`onTap`、`onMove`、`onDrag`、`onScroll`、`onContextMenu` | 页面处理业务状态，组件手势态走 `ui.state` | 本文，carousel / tiltCard 内部使用 |
| `panel` | 主题矩形包装 | `size`、`theme`、`style`、底层 rect API | 无业务状态 | 本文、demo |
| `card` | 主题卡片容器 | `size`、`padding`、`theme`、`style`、`content` | 无业务状态，内部只声明背景和内容 Stack | 本文、layout_regression_viewer |
| `layoutDebugOverlay` | 布局边界调试覆盖层 | `width`、`height`、`inset`、`label` | 无业务状态，手动传入被观察区域尺寸 | 本文、layout_regression_viewer |
| `text` | 主题文本包装 | `text`、`fontSize`、`theme`、`style` | 无业务状态 | 本文、demo |
| `label` | 垂直居中的主题文本 | `text`、`size`、`fontSize`、`theme` | 无业务状态 | [桌面指南](desktop-ui.md) |
| `image` | 主题图片包装 | `source`、`cover`、`contain`、`theme`、`style` | 资源缓存归 Runtime | 本文 |
| `theme` | 主题 token 和视觉辅助 | `light/dark`、`pageVisuals`、`fieldVisuals` | 无业务状态 | 本文、gallery |
| `workshop::neumorphicButton` | 拟态按钮 | `size`、`text`、`theme`、`transition`、`onClick` | 视觉按压态走 `ui.state`，页面处理业务回调 | 本文、gallery More |
| `workshop::heartSwitch` | 爱心开关 | `size`、`checked`、`theme`、`transition`、`onChange` | 页面持有 checked，庆祝动画计时走 `ui.state` | 本文、gallery More |
| `workshop::tiltCard` | 鼠标跟随倾斜卡片 | `size`、`title`、`subtitle`、`theme`、`maxTilt`、`transition` | 组件持有纯视觉 pointer/tilt 状态 | 本文、gallery More |
| `workshop::cardSlider` | 图文轮播 | `items`、`currentIndex`、`autoPlay`、`interval`、`duration`、`tilt`、`onChange` | 组件维护过渡状态，可由页面指定索引 | [工坊](#workshop) |

## 基本约定

- 组件 id 必须稳定，内部子节点使用 `id + ".name"`。
- 组件 API 使用 lowerCamelCase，例如 `datePicker`、`timePicker`、`colorPicker`。
- 组件文档只写标准入口和标准方法名。
- 大多数组件是受控组件：页面传入当前值，组件通过回调返回 next value。
- 组件不保存业务状态，不提供生命周期钩子。
- 需要动画时优先使用组件的 `.transition(...)`，或者组件内部固定的 DSL transition。
- 弹层类组件一般提供 `.zIndex(...)`，页面需要保证它们排在普通内容之上。
- 弹层、侧边栏、菜单和浮层需要在遮罩或面板背景上放 interactive blocker，用透明或实体 hit rect 阻断下层 hover / click / focus。
- `.style(...)` 用于完全覆盖样式结构，`.theme(tokens)` 用于按当前主题重建样式。
- 组件内部不应该 `new` primitive、不绕过 Runtime、不自己读取原始鼠标状态。
- `components/workshop/` 用于高度定制、视觉风格强的创意组件；基础容器和通用控件仍放在 `components/` 根目录。

## Theme

主题定义在 `components/theme.h`，常用入口：

```cpp
const auto dark = components::theme::dark();
const auto light = components::theme::light();

const auto page = components::theme::pageVisuals(dark);
const auto field = components::theme::fieldVisuals(dark);
```

`ThemeColorTokens::metrics` 是所有组件共享的尺寸入口，分成四组：

| 组 | 访问方式 | 用途 |
| --- | --- | --- |
| `TypographyTokens` | `tokens.metrics.typography` | 正文、标签、标题、图表与弹层文字字号，以及行距档位 |
| `SpacingTokens` | `tokens.metrics.spacing` | 内容 inset、控件 gap、页面和弹层边距 |
| `RadiusTokens` | `tokens.metrics.radius` | 控件、卡片、菜单、弹层和 full radius |
| `ControlSizeTokens` | `tokens.metrics.control` | indicator、field、menu item、switch、navigation 和 scrollbar 尺寸 |

组件调用 `.theme(tokens)` 时会同时读取颜色和 metric。没有显式设置尺寸时使用 metric；显式 `.fontSize(...)`、`.size(...)`、`.radius(...)`、`.padding(...)` 等调用仍然优先，因此现有桌面布局不会被默认主题重写。

```cpp
auto tokens = components::theme::dark();
tokens.metrics.typography.body = 17.0f;
tokens.metrics.spacing.content = 14.0f;
tokens.metrics.radius.control = 9.0f;
tokens.metrics.control.input = 44.0f;

components::dropdown(ui, "settings.theme")
    .theme(tokens)
    .items({"System", "Light", "Dark"})
    .build();
```

Gallery 的 Style 页面会展示全部 typography、line gap、spacing、radius、control-size、Page Visual 和 Field Visual token，可直接检查当前主题的实际像素值和派生结果。
Windows 上 Gallery 默认跟随系统应用深浅主题，并同步系统标题栏；Windows 11 支持同步原生边框颜色，Windows 10 的原生边框颜色由系统管理。手动切换夜间模式会关闭跟随，可在 Settings 中重新开启。其他平台保留原有默认深色主题和系统窗口装饰。

需要同步 Windows 原生标题栏的应用可在 `DslAppConfig` 中使用 `.windowDarkMode([] { return dark; })`，该回调在 UI 线程更新时读取；未设置时窗口装饰保持平台默认。系统主题变化时应用仍需由平台事件或 `app::requestUpdate()` 唤醒。

当前提供：

| API | 说明 |
| --- | --- |
| `color(r, g, b, a)` | 创建 `eui::Color` |
| `withAlpha(color, alpha)` | 替换 alpha |
| `withOpacity(color, opacity)` | 按比例调整 alpha |
| `light()` / `dark()` | 基础明暗主题 |
| `pageVisuals(tokens)` | 页面标题、正文、卡片、间距等 token |
| `fieldVisuals(tokens)` | 输入控件圆角、padding、focus、弹层阴影等 token |
| `resolveFieldFill(...)` | 按 hover / active 计算字段背景 |
| `buttonHover(...)` | 按主题计算按钮 hover 色 |
| `buttonPressed(...)` | 按主题计算按钮 pressed 色 |
| `border(...)` | 常用边框 |
| `buttonBorder(...)` | 按钮边框 |
| `shadow(...)` | 通用阴影 |
| `buttonShadow(...)` | 按钮阴影 |
| `panelShadow(...)` | 面板阴影 |
| `popupShadow(...)` | 弹层阴影 |

## 基础包装

`panel`、`text`、`image` 返回的仍然是 core DSL builder，所以可以继续链式调用底层能力。

```cpp
components::panel(ui, "card", tokens)
    .size(360.0f, 220.0f)
    .transition(0.18f)
    .build();

components::text(ui, "title", tokens)
    .size(420.0f, 48.0f)
    .text("EUI Gallery")
    .fontSize(38.0f)
    .horizontalAlign(eui::HorizontalAlign::Center)
    .verticalAlign(eui::VerticalAlign::Center)
    .build();

components::image(ui, "cover", tokens)
    .size(320.0f, 180.0f)
    .source("assets/icon.png")
    .cover()
    .build();
```

`text.h` 还提供 `titleTextStyle(tokens)`、`subtitleTextStyle(tokens)`、`bodyTextStyle(tokens)`，用于快速生成 `eui::TextStyle`。

### card / layoutDebugOverlay

`card` 是基础容器组件，用于统一背景、圆角、边框、阴影和内容 inset。它仍然只声明 `Stack + Rect + content Stack`，不会保存业务状态。内容回调内的坐标从 inset 后的内容区域开始计算。

```cpp
components::card(ui, "settings.card")
    .position(24.0f, 80.0f)
    .size(360.0f, 180.0f)
    .padding(18.0f)
    .theme(tokens)
    .content([&] {
        ui.text("settings.card.title")
            .size(324.0f, 28.0f)
            .text("Settings")
            .fontSize(20.0f)
            .verticalAlign(eui::VerticalAlign::Center)
            .build();
    })
    .build();
```

常用 API：`position`、`x`、`y`、`size`、`width`、`height`、`wrapContentHeight`、`padding`、`style`、`theme`、`color`、`radius`、`border`、`shadow`、`opacity`、`zIndex`、`content`。

`layoutDebugOverlay` 用于视觉定位布局问题。它只根据传入的 `width`、`height`、`inset` 绘制 frame / padding / content 边界，不读取目标组件的实际 frame。调试时需要把它放在和目标区域相同的位置和尺寸上；如果放进 Row / Column / Flow 作为纯覆盖层，应使用 `.ignoreLayout()`，避免调试层参与布局、撑开 wrapContent 或影响 scrollView 内容高度。

```cpp
ui.stack("settings.card.debug.anchor")
    .position(24.0f, 80.0f)
    .size(360.0f, 180.0f)
    .ignoreLayout()
    .content([&] {
        components::layoutDebugOverlay(
            ui,
            "settings.card.debug",
            360.0f,
            180.0f,
            18.0f,
            "frame / padding / content");
    })
    .build();
```

`tests/fixtures/layout_regression_viewer.cpp` 覆盖 `padding`、`wrapContentHeight`、`fill`、overlay 背景、flex 边界和 `scrollView` 内容高度；`tests/fixtures/text_alignment_viewer.cpp` 用于观察不同字体和文本类型的垂直居中基线。

## 控件

### button

```cpp
components::button(ui, "save")
    .size(180.0f, 54.0f)
    .theme(tokens)
    .icon(0xF0C7)
    .text("Save")
    .transition(0.18f)
    .onClick([] {
        // update page state
    })
    .build();
```

常用 API：`size`、`scale`、`text`、`icon`、`fontSize`、`iconSize`、`textColor`、`iconColor`、`style`、`theme`、`radius`、`opacity`、`disabled`、`translate`、`translateX`、`translateY`、`pressScale`、`border`、`shadow`、`colors`、`transition`、`onClick`、`onContextMenu`。

按钮内部是 `Stack + Rect + Row + Text`。按压缩放作用在外层 stack，背景、图标和文字会一起动。

按钮事件语义：

- `.onPress(...)`：指针在按钮内按下时立即触发。
- `.onRelease(...)`：从按钮开始按压后，指针松开时触发。
- `.onClick(...)`：必须在按钮内按下，并在按钮内松开后触发；按下后移出按钮再松开不会触发。这是默认命令按钮的预期行为。

### checkbox / radio / toggleSwitch

这些都是受控组件，页面传当前值，回调里写回状态。

```cpp
components::checkbox(ui, "remember")
    .theme(tokens)
    .checked(remember)
    .text("Remember me")
    .onChange([&](bool value) {
        remember = value;
    })
    .build();

components::radio(ui, "mode.a")
    .selected(mode == 0)
    .text("Mode A")
    .onChange([&](bool selected) {
        if (selected) {
            mode = 0;
        }
    })
    .build();

components::toggleSwitch(ui, "motion")
    .checked(enableMotion)
    .text("Motion")
    .onChange([&](bool value) {
        enableMotion = value;
    })
    .build();
```

`checkbox` 支持 `size`、`checked`、`text`、`fontSize`、`boxSize`、`style`、`theme`、`transition`、`onChange`。

`radio` 支持 `size`、`selected`、`text`、`fontSize`、`dotSize`、`style`、`theme`、`transition`、`onChange`。

`toggleSwitch` 支持 `size`、`checked`、`text`、`fontSize`、`trackSize`、`style`、`theme`、`transition`、`onChange`。

### progress / slider

```cpp
components::progress(ui, "loading")
    .theme(tokens)
    .size(320.0f, 14.0f)
    .value(progress)
    .build();

components::slider(ui, "volume")
    .theme(tokens)
    .size(320.0f, 34.0f)
    .value(volume)
    .onChange([&](float value) {
        volume = value;
    })
    .build();
```

`progress` 支持 `size`、`value`、`style`、`theme`、`transition`。

`slider` 支持 `size`、`value`、`bind`、`range`、`step`、`style`、`theme`、`transition`、`onChange`。默认范围为 0..1；设置 range 后，value/bind/onChange 使用业务值，step 同时作用于拖动和键盘。步长相对最小值，两个端点始终可达：`range(10,110).step(30)` 的合法刻度为 10、40、70、100、110，从 110 按左键返回 100。连续模式及 PageUp/Down 规则见[桌面指南](desktop-ui.md#slider-业务范围)。滑块用透明 hit rect 处理点击和拖拽。

### markdown

`markdown` 是基于 MD4C 的显示组件。它不进入 core primitive，也不执行 HTML/CSS；组件把 Markdown 解析结果组合成现有 DSL 图元。组件内部会按 source、宽度和文本样式缓存解析结果与行内排版结果，避免稳定 Markdown 在反复 compose 时重复解析和测量；缓存归属当前 `ui.state` 生命周期，不改变显示结果。

```cpp
components::markdown(ui, "doc")
    .theme(tokens)
    .width(720.0f)
    .markdown(markdownText)
    .wrapContentHeight()
    .build();
```

常用 API：`markdown`、`width`、`size`、`height`、`wrapContentHeight`、`margin`、`position`、`theme`、`style`、`zIndex`。

当前接入 MD4C 的 block/span/text 回调面：标题、段落、引用、无序/有序/任务列表、分隔线、fenced/indented code、HTML block、表格、表格对齐、emphasis、strong、link/autolink、image、inline code、strikethrough、LaTeX math、wiki link、underline、inline HTML、entity、soft/hard break 等。inline code、link/autolink、image、LaTeX math、wiki link、inline HTML、删除线和下划线会在组件内部 line-box 排版中映射为可见文本、胶囊或装饰线；HTML/CSS 不执行，图片不会加载真实资源，而是显示为占位文本。代码、引用、HTML block 和表格使用块级样式显示。

### mouseArea

`mouseArea` 是通用输入热区，不负责业务状态，也不画默认 UI。它适合给 canvas、图片、卡片、carousel、时间轴这类区域补一层统一的鼠标/触摸板输入 API。

普通按钮、菜单项等简单点击直接在可视图元上绑定 DSL 回调，不必额外包一层 `mouseArea`。只有独立/透明热区，或需要局部坐标、拖拽、滚轮、右键和 click-after-drag 抑制时才使用它。弹窗、下拉菜单、侧栏等仅用于阻止事件穿透的透明面板使用 `.blockPointer()`，不要写空的 `.onClick([] {})`；完整规则见 [事件](events.md#热区选型与命名规范)。

```cpp
components::mouseArea(ui, "stage.input")
    .size(width, height)
    .acceptedButtons(eui::PointerButton::Left |
                     eui::PointerButton::Middle |
                     eui::PointerButton::Right)
    .scrollStep(0.18f)
    .maxScrollStep(1.0f)
    .dragThreshold(3.0f)
    .onTap([](const components::MouseEvent& event) {
        // event.x / event.y 是热区内逻辑坐标
    })
    .onHover([](bool hover) {
        // hover changed
    })
    .onMove([](const components::MouseEvent& event) {
        // hover 时持续返回热区内局部坐标，可用于 pointer tilt / spotlight
    })
    .onDragStart([](const components::MouseEvent& event) {
        // drag threshold crossed
    })
    .onDrag([](const components::MouseDragEvent& event) {
        if (event.button == eui::PointerButton::Middle) {
            // 中键拖动；totalX / totalY 是从按下开始的逻辑位移
        }
    })
    .onScroll([](const components::MouseScrollEvent& event) {
        // event.stepY 已按 scrollStep 和 maxScrollStep 归一
    })
    .onContextMenu([](const components::MouseEvent& event) {
        // right click
    })
    .build();
```

常用 API：`position`、`size`、`zIndex`、`radius`、`color`、`cursor`、`disabled`、`acceptedButtons`、`scrollStep`、`maxScrollStep`、`dragThreshold`、`suppressClickAfterDrag`、`onTap`、`onPress`、`onRelease`、`onHover`、`onEnter`、`onLeave`、`onMove`、`onDragStart`、`onDrag`、`onDragEnd`、`onScroll`、`onContextMenu`。

`MouseEvent` 提供局部坐标 `x/y`、全局逻辑坐标 `globalX/globalY`、本次位移 `deltaX/deltaY`、热区 bounds、`action`、触发按钮 `button`、完整按钮集合 `buttons` 和修饰键 `modifiers`。`MouseDragEvent` 额外提供 `totalX/totalY`，并始终保留开始捕获的按钮。默认只接受左键；中键、右键和侧键必须通过 `acceptedButtons` 显式启用。`MouseScrollEvent` 提供原始滚轮 `deltaX/deltaY` 和处理后的 `stepX/stepY`。

### input

```cpp
components::input(ui, "name")
    .theme(tokens)
    .size(280.0f, 42.0f)
    .value(name)
    .placeholder("Hello EUI-NEO 😉")
    .fontFamily("monospace")
    .onChange([&](const std::string& value) {
        name = value;
    })
    .onEnter([] {
        // submit
    })
    .build();
```

支持 `size`、`value`、`placeholder`、`multiline`、`password`、`scrollbar`、`fontSize`、`fontFamily`、`inset`、`style`、`theme`、`transition`、`onChange`、`onEnter`、`onFocus`。

`.password()` 只改变显示层：每个 UTF-8 code point 显示为一个 `*`，`value`、`bind`、`onChange` 和编辑操作仍使用原文。密码模式强制单行布局、禁用复制/剪切，并从无障碍 value 中省略原文；右侧眼睛图标可切换当前字段的显示状态。需要提交或校验时仍使用页面持有的业务值。密码字段不应把原文写入日志或错误提示。

```cpp
components::input(ui, "password")
    .size(280.0f, 42.0f)
    .password()
    .value(password)
    .accessibleName("Password")
    .onChange([&](const std::string& value) { password = value; })
    .build();
```

多行编辑器可以显式开启垂直滚动条，默认关闭：

```cpp
components::input(ui, "editor")
    .size(640.0f, 400.0f)
    .multiline()
    .scrollbar(true)
    .value(document)
    .onChange([&](const std::string& value) { document = value; })
    .build();
```

`.scrollbar()` 等同于 `.scrollbar(true)`，仅作用于多行模式；文本溢出时显示滚动条，内容缩短后自动隐藏。开启时始终预留右侧槽位，保持换行宽度稳定。支持滚轮、点击轨道和拖动滑块，操作滚动条不会改变光标、选区或抢走输入焦点；继续输入或键盘导航时恢复光标跟随。`.scrollbar(false)` 只隐藏滚动条，不关闭原有的滚轮滚动。滚动条颜色随 `.theme(tokens)` 设置。

多行绘制只创建可见行的文本元素。编辑时只重新测量受影响的硬换行段落，其余段落保留原有 metrics；字体、字号或可用宽度改变时重新排版。IME 预编辑文字在展示副本中替换选区、参与换行，提交前不修改文档或撤销历史，提交/取消后释放展示副本并回收其排版缓存。这样在行中间输入时，后面的文字会让出空间，不再叠画。

撤销与重做历史默认合计限制为 8 MiB，并保持每个栈最多 128 个快照。可用 `.undoByteBudget(2 * 1024 * 1024)` 调整，0 关闭历史；按快照对象与字符串容量计费，不含当前文档和 vector 预留槽位。超预算先淘汰另一方向的旧记录，单个快照超预算时不保留。当前仍使用完整字符串，初次加载、调整宽度和超长单段落仍需完整测量对应文本；不是 VS Code 的 piece table/分页编辑器，也不保证任意大小文件无延迟。样式的颜色可使用 HEX，例如 `style.background = "#1E293B"`；格式和校验方式见 [DSL 颜色](dsl.md#颜色)。

当前 input 支持 focus、点击定位光标、拖动选择、Shift+方向键选择、Ctrl+A/C/X/V/Z、Cmd+A/C/X/V/Z、Ctrl+Y、Ctrl+Shift+Z、Cmd+Shift+Z、Backspace、Delete、Enter、单行和多行模式，并会把系统 IME 候选框锚定到当前光标位置。Windows/SDL 文本编辑事件会把 IME 预编辑文字透传给 input，并在光标处按输入框字体自绘组合串；Windows 下会抑制系统组合窗口，保留系统候选窗口。光标、选择、删除、撤销、重做和横向滚动基于 `TextPrimitive::measureTextMetrics(...)` 的 shaped caret stops；这些 stops 使用 UTF-8 byte offset，并与实际渲染的 fallback、emoji 缩放和 glyph advance 保持一致，适配 emoji、CJK、阿拉伯连字和组合符号。多行模式依据滚动位置计算可见行范围，每行使用相对文本 viewport 的 frame，再由 viewport clip 裁剪。默认字体族是跨平台 `monospace`；如果系统等宽字体路径不存在，会继续尝试默认 UI 字体和系统 UI 字体兜底。默认占位文本是 `Hello EUI-NEO 😉`。

`input` 只有在多行模式且文本内容确实可以纵向滚动时，才会注册内部滚轮处理。单行输入框、内容未超出输入框的多行输入框不会消费滚轮事件；鼠标停在这类输入框上时，外层 `scrollView` 仍然可以继续滚动。

### segmented / tabs

```cpp
components::segmented(ui, "density")
    .items({"Compact", "Normal", "Comfort"})
    .selected(density)
    .onChange([&](int index) {
        density = index;
    })
    .build();

components::tabs(ui, "main.tabs")
    .items({"Style", "Bing", "Settings"})
    .selected(tab)
    .onChange([&](int index) {
        tab = index;
    })
    .build();
```

两者都支持 `size`、`items`、`selected`、`fontSize`、`style`、`theme`、`transition`、`onChange`。

### navbar

导航项按 `{id, label, icon, value}` 声明。`selected(...)` 与 `onChange(...)` 都使用 `NavbarItem::value`，调整显示顺序时可以保留当前选择。`id` 用于区分节点，`value` 用于路由，两者都应保持唯一。

```cpp
auto* page = &ui.state<int>("navigation.page");
components::navbar(ui, "navigation")
    .size(220, 480)
    .brand("Workspace", 0xF015)
    .items({{"overview", "概览", 0xF015, 0},
            {"settings", "设置", 0xF013, 20}})
    .selected(*page)
    .onChange([page](int value) { *page = value; });
```

窄窗口可调整宽度并调用 `.compact()`。底部独立操作通过 `.footer(text, icon, onClick)` 声明。

### stepper

`stepper` 是紧凑的受控数字步进器，适合调整数值、寄存器值、不同进制编号等场景。组件内部提供减号按钮、格式化数值显示和加号按钮。

```cpp
components::stepper(ui, "register.hex")
    .size(190.0f, 40.0f)
    .value(registerValue)
    .step(1)
    .base(16)
    .bitWidth(16)
    .theme(tokens)
    .onChange([&](long long value) {
        registerValue = static_cast<int>(value);
    })
    .build();
```

支持：

- `size`
- `value`
- `step`
- `min`
- `max`
- `base`
- `digits`
- `bitWidth`
- `showBasePrefix`
- `prefix`
- `uppercase`
- `fontSize`
- `style`
- `theme`
- `transition`
- `onChange`

说明：

- `base` 当前支持 `2 - 36`。
- `digits` 用于固定显示位数，不足时左侧补 `0`。
- `bitWidth` 会在未显式设置 `min/max` 时自动把范围限制为 `0` 到该位宽可表示的最大值，并推导常见显示位数，例如 `8-bit binary -> 8 digits`、`16-bit hex -> 4 digits`。
- `showBasePrefix(true)` 时，二进制/八进制/十六进制默认显示 `0b` / `0o` / `0x` 前缀；也可以通过 `prefix(...)` 自定义。

### scroll

`scroll` 只绘制滚动条，并把 track/thumb 绑定到 Runtime 滚动状态。它不直接持有内容；内容裁剪和位移应交给同一个 Runtime scroll state，通常由 `scrollView` 统一创建。

```cpp
ui.stack("list.viewport")
    .size(360.0f, 260.0f)
    .clip()
    .scrollState("list.viewport", scrollY, contentHeight - 260.0f, 48.0f)
    .onScrollOffsetChanged([&](float value) {
        scrollY = value;
    })
    .content([&] {
        ui.column("list.content")
            .size(360.0f, contentHeight)
            .scrollContentFrom("list.viewport")
            .build();
    })
    .build();

components::scroll(ui, "list.scroll")
    .scrollStateId("list.viewport")
    .size(8.0f, 260.0f)
    .viewport(260.0f)
    .content(contentHeight)
    .offset(scrollY)
    .build();
```

支持 `x`、`y`、`position`、`size`、`scrollStateId`、`offset`、`viewport`、`content`、`step`、`zIndex`、`style`、`theme`、`transition`。

### scrollView

`scrollView` 自动测量内容高度，按需显示滚动条，并把偏移回传给页面。滚轮惯性按时间衰减，同向滚动会累加速度，反向输入立即反转，到达边界后停止。直接拖动滚动条不使用惯性。普通滚动只更新变换和视口脏区。启用 `.composeOnScrollOffsetChange()` 或写回已订阅的 `Signal` 时，偏移变化也会触发重组。

```cpp
components::scrollView(ui, "page.body")
    .theme(tokens)
    .size(640.0f, 420.0f)
    .offset(scrollY)
    .gap(18.0f)
    .step(48.0f)
    .onChange([&](float value) {
        scrollY = value;
    })
    .content([&](eui::Ui& contentUi, float contentWidth, float viewportHeight) {
        contentUi.column("page.sections")
            .width(contentWidth)
            .height(eui::SizeValue::wrapContent())
            .gap(18.0f)
            .content([&] {
                // compose scroll content here
            })
            .build();
    })
    .build();
```

支持 `size`、`offset`、`bind`、`gap`、`step`、`scrollbarWidth`、`scrollbarGap`、`reserveScrollbar`、`zIndex`、`style`、`theme`、`transition`、`contentKey`、`contentHeight`、`composeOnScrollOffsetChange`、`onChange`、`content(...)`。

`step` 表示一个单位滚轮输入最终产生的逻辑总位移，不是每个动画帧的位移；默认值是 `48.0f`。惯性推进期间 offset 每次变化都会调用 `onChange`。`scroll` 和 `virtualList` 使用相同的 `step` 语义。

重新 compose 时，改变 `offset` 会更新已有 Runtime scroll state，而不只设置首次位置。
程序跳转会清除原惯性速度；`onChange` 回写当前实际位置不会中断惯性，未改变的配置值
也不会覆盖用户正在进行的滚动。内容增长后要跟随底部，应传入新的底部 offset；内容缩短
仍按新的最大值钳制。程序更新会使 viewport 失效重绘，不额外调用 `onChange`。

使用建议：

- 需要“滚动区域自动更新，不想手动维护内容高度”时，优先用 `scrollView`。
- 优先用 `.content([](eui::Ui& body) { ... })`，每次构建只执行一次声明，滚动条出现时重新测量已有节点。
- 三参数回调可以根据宽度改变内容。自动测量时可能先在临时 Ui 上执行一次，再在真实 Ui 上执行一次。务必使用回调传入的 Ui。加上 `.reserveScrollbar()` 可固定可用宽度，回调只执行一次。
- 内容高度稳定、但 compose 成本较高时，可以传 `contentKey(...)` 复用测量高度；key 必须包含会改变内容高度的状态，例如主题密度、展开项、数据版本或筛选条件。未传 key 时保持每次自动测量。
- 已知完整内容高度时，传 `contentHeight(height)` 跳过测量组合，内容回调每次只执行一次。高度使用逻辑单位，包含内容间距；文本换行宽度需扣除滚动条和间距。尺寸或数据变化后更新高度；负值或非有限值恢复自动测量。
- Markdown `viewport(...)` 等按 offset 构建内容的场景，使用 `composeOnScrollOffsetChange()`，并在 `onChange` 中回写 offset。默认关闭，普通静态内容滚动只更新 Runtime 变换。
- 如果内容测量要完全自定义，可以使用底层 `scroll`，但滚动内容和滚动条必须绑定同一个 Runtime scroll state。

### virtualList

`virtualList` 是固定行高的纵向虚拟列表。它用 `itemCount * rowHeight` 作为总滚动高度，但只 compose 当前 viewport 和 overscan 范围内的可见 slot，适合几千到几百万行的列表。行回调里的 `index` 是真实数据行号，`rowId` 是可复用的可见 slot id；业务状态应该按真实 index 或数据 key 存在页面层，不要绑在 slot id 上。

```cpp
auto& listOffset = ui.state<eui::Signal<double>>("logs.offset");

components::virtualList(ui, "logs.virtual")
    .size(520.0f, 300.0f)
    .itemCount(1000000)
    .rowHeight(32.0f)
    .bind(listOffset)
    .step(64.0f)
    .overscanViewports(1.0f)
    .row([&](eui::Ui& rowUi, const std::string& rowId, auto index, float rowWidth, float rowHeight) {
        rowUi.text(rowId + ".text")
            .size(rowWidth, rowHeight)
            .text("row " + std::to_string(index))
            .fontSize(14.0f)
            .lineHeight(18.0f)
            .verticalAlign(eui::VerticalAlign::Center)
            .build();
    })
    .build();
```

支持 `x`、`y`、`position`、`size`、`itemCount`、`rowHeight`、`offset`、`bind`、`step`、`overscanViewports`、`scrollbarWidth`、`scrollbarGap`、`scrollbarInset`、`composeOnScrollOffsetChange`、`zIndex`、`style`、`theme`、`transition`、`onChange`、`onPreciseChange`、`row(...)`。

超长列表建议用 `Signal<double>` 保存偏移，或使用 `.offset(double)` 配合 `.onPreciseChange([](double value) { ... })`。这样在列表末端也能保留小数位移。原有的 `Signal<float>` 和 `onChange(float)` 仍可用。

`scrollbarInset` 为滚动条上下留白，不改变数据视口。默认情况下，列表在首个预取行发生变化时请求重建槽位。若每一行的绘制依赖视口坐标，可启用 `composeOnScrollOffsetChange(true)`。`.bind(...)` 还会订阅偏移变化。如果只需记住滚动位置并跨行更新内容，使用普通 `double` 配合 `.offset(...)` 和 `.onPreciseChange(...)`。

使用建议：

- 固定行高、数据量很大时用 `virtualList`；普通复杂页面或内容高度由子元素自然撑开时继续用 `scrollView`。
- 行内容应根据传入的真实 `index` 渲染，slot id 只用于内部元素稳定复用。
- 组件内部使用局部坐标渲染可见行，避免超大滚动 offset 下的 float 精度问题。

### virtualMasonry

`virtualMasonry` 按当前最短列放置下一张卡片。`itemHeight(index, width)` 给出卡片的逻辑高度，`item(...)` 只为视口和预取区内的卡片声明节点。完整应用见[三列风景卡片](https://sudoevolve.github.io/EUI-NEO/#case/virtual_masonry)。

```cpp
auto& offset = ui.state<eui::Signal<float>>("tiles.offset");
components::virtualMasonry(ui, "tiles")
    .size(620, 360)
    .columns(3)
    .gap(12)
    .itemCount(1000)
    .bind(offset)
    .overscanViewports(0.5f)
    .itemHeight([](std::int64_t index, float width) {
        return width * (0.6f + 0.2f * static_cast<float>(index % 3));
    })
    .item([](eui::Ui& body, const std::string& id, std::int64_t index,
             float width, float height) {
        body.rect(id + ".bg").size(width, height).radius(8).color("#4867DA");
        body.text(id + ".label").position(12, 12).color("#FFFFFF")
            .text("No. " + std::to_string(index + 1));
    });
```

- 布局阶段仍要计算全部项目的位置。出现滚动条后，列宽改变可能导致再次测量。`itemHeight` 应直接使用已知尺寸或图片宽高比，避免在这里加载图片或发起网络请求。
- 子节点以回调传入的 `id` 为前缀。若数据会重新排序，选中状态、收藏标记等业务数据应按稳定的数据键保存。
- 可以通过 `.endReachedThresholdViewports(...)` 设置预加载阈值。靠近底部时 `.onEndReached(...)` 可能多次执行，分页加载要检查是否已有请求在途。

## 弹层和反馈

### dialog

```cpp
components::dialog(ui, "confirm")
    .open(showDialog)
    .screen(screen.width, screen.height)
    .title("Confirm")
    .message("Apply these changes?")
    .primaryText("Apply")
    .secondaryText("Cancel")
    .onPrimary([&] {
        showDialog = false;
    })
    .onSecondary([&] {
        showDialog = false;
    })
    .onOpenChange([&](bool open) {
        showDialog = open;
    })
    .build();
```

支持 `open`、`screen`、`size`、`title`、`message`、`primaryText`、`secondaryText`、`style`、`theme`、`transition`、`zIndex`、`onPrimary`、`onSecondary`、`onOpenChange`。

`dialog` 会绘制 backdrop，并用透明 hit rect 吃掉后面内容的 hover、click 和 scroll。打开/关闭动画作用在整体面板上，内容跟着外层一起动。

### sidebar

```cpp
components::sidebar(ui, "workshop.sidebar")
    .theme(themeColors())
    .size(screen.width, screen.height)
    .drawerWidth(430.0f)
    .open(showSidebar)
    .title("Workshop")
    .onOpenChange([&](bool open) {
        showSidebar = open;
    })
    .content([&](eui::Ui& panelUi, float width, float height) {
        panelUi.text("workshop.empty")
            .size(width, 28.0f)
            .text("Place custom workshop components here.")
            .fontSize(16.0f)
            .lineHeight(22.0f)
            .build();
    })
    .build();
```

支持 `size`、`drawerWidth`、`open`、`title`、`eyebrow`、`theme`、`transition`、`zIndex`、`onOpenChange`、`content(...)`。

`sidebar` 默认绘制标题、eyebrow 和关闭按钮。抽屉内容通过 `.content(...)` 声明。打开后，点击左侧遮罩会关闭抽屉，遮罩和面板背景都会阻断下层点击、滚动和焦点。默认过渡使用 `OutExpo`，时长约 `0.92s`。

### workshop

`components/workshop/` 放高度定制化组件，适合从网页创意组件、动效片段或品牌化控件迁移到 EUI-NEO。它们仍然通过 `components/components.h` 和 `eui_neo.h` 导出，但命名空间放在 `components::workshop` 下，避免和基础组件混在一起。

```cpp
components::workshop::neumorphicButton(ui, "demo.neumorphic")
    .theme(themeColors())
    .size(310.0f, 92.0f)
    .fontSize(32.0f)
    .text("Click me")
    .transition(pageTransition())
    .onClick([] {
        // update page state
    })
    .build();
```

`neumorphicButton` 使用 `Stack + Rect + Text` 组合拟态按钮：凸起态由两层外阴影构成，按压态使用底层 `.insetShadow(...)` 绘制裁剪在圆角内部的内阴影。组件会按 `.theme(tokens)` 派生明暗模式颜色，并尽量和所在容器 surface 衔接。

```cpp
components::workshop::heartSwitch(ui, "demo.heart")
    .theme(themeColors())
    .size(64.0f, 64.0f)
    .checked(liked)
    .onChange([&](bool value) {
        liked = value;
    })
    .build();
```

`heartSwitch` 复刻网页 SVG 爱心开关：outline / filled 图标 path 内联在组件头文件中，并通过一等 DSL SVG 源 `ui.svg(...).source(svg)` 渲染。这样组件不依赖额外 asset 文件，不写临时 SVG 文件，也避免用基础 rect / polygon 近似 SVG 形状。

```cpp
components::workshop::tiltCard(ui, "demo.tilt")
    .theme(themeColors())
    .size(318.0f, 178.0f)
    .title("Tilt Card")
    .subtitle("Pointer driven perspective card.")
    .maxTilt(0.22f)
    .build();
```

`tiltCard` 使用 `Stack + Rect + Text + mouseArea` 组合卡片。组件内部用 `mouseArea` 提供稳定命中区，再通过 Runtime 级 `.runtimePointerTiltFrom(...)` 读取当前指针位置并直接驱动 `.rotateX(...)` / `.rotateY(...)` / `.perspective(...)` 变换，避免 hover 移动时反复触发组件重组。更通用的高频 pointer-follow 视觉变换可用 `.runtimePointerTransformFrom(...)` 直接驱动 rotate / translate / hover scale；只有 Runtime 暂时无法表达，或确实需要回调更新业务状态时，才应在组件内使用 `mouseArea.onMove(...)`。

`components::workshop::cardSlider(ui, id)` 的 `.items(...)` 接收 `CardSliderItem{source, title, subtitle, description}` 列表。`.currentIndex(index)` 指定卡片，`.onChange(...)` 接收切换后的索引。`.autoPlay()` 启用自动切换，`.interval(seconds)` 控制切换间隔，`.duration(seconds)` 控制过渡时长。需要固定平面效果时使用 `.tilt(false)`。

工坊组件允许持有少量纯视觉交互态，例如按下时切换内外阴影，但业务状态仍应留在页面或业务层。迁移网页组件时参考 [components/workshop/SKILL.md](../../components/workshop/SKILL.md)。

### toast

```cpp
components::toast(ui, "saved.toast")
    .visible(showToast)
    .screen(screen.width, screen.height)
    .title("Saved")
    .message("Your changes were saved.")
    .icon(0xF00C)
    .duration(2.4f)
    .onAutoDismiss([&] {
        showToast = false;
    })
    .onDismiss([&] {
        showToast = false;
    })
    .build();
```

支持 `visible`、`bindVisible`、`screen`、`size`、`title`、`message`、`icon`、`style`、`theme`、`transition`、`zIndex`、`duration`、`onAutoDismiss`、`onDismiss`。

`duration(0.0f)` 禁用自动关闭。手动关闭触发 `onDismiss`，超时触发 `onAutoDismiss`，未设置后者时回退到 `onDismiss`。使用 `.bindVisible(signal)` 时，两种关闭方式都会先写回 `false`。

### tooltip

```cpp
components::tooltip(ui, "usage.tip")
    .anchor(120.0f, 88.0f)
    .value("32%")
    .source("usage.point.0")
    .bounds(206.0f, 236.0f)
    .build();
```

支持 `anchor`、`value`、`source`、`bounds`、`style`、`theme`、`zIndex`。`source(...)` 会把 tooltip 透明度绑定到目标元素 hover。

tooltip 使用 `Rect + Text + Polygon` 组合绘制，指针基于支持圆角和独立 shader 抗锯齿的 `Polygon`，避免尖角锯齿感。图表组件复用同一个 tooltip 实现。

### contextMenu

```cpp
components::contextMenu(ui, "item.menu")
    .open(menuOpen)
    .screen(screen.width, screen.height)
    .position(menuX, menuY)
    .items(std::vector<components::ContextMenuItem>{
        {"Rename"},
        {"Copy", {{"Token"}, {"Style", {{"CSS"}, {"JSON"}}}}},
        {"Delete"}
    })
    .onSelectPath([&](const std::vector<int>& path) {
        menuOpen = false;
        selectedActionPath = path;
    })
    .onOpenChange([&](bool open) {
        menuOpen = open;
    })
    .build();
```

`ContextMenuItem` 使用 `children` 递归描述任意层级。悬停含子项的菜单项会展开下一列；子菜单会根据屏幕空间自动向左或向右展开，并保持在屏幕纵向范围内。`onSelectPath` 返回从根到叶子的索引路径，例如 `{1, 1, 0}`。原有的 `items(std::vector<std::string>)` 和 `onSelect(int)` 保持兼容，适用于单级菜单。

支持 `open`、`screen`、`position`、`size(width, itemHeight)`、`items`、`style`、`theme`、`transition`、`zIndex`、`onSelect`、`onSelectPath`、`onOpenChange`。

右键菜单会根据 `screen` 把弹层限制在屏幕内，并绘制全屏透明 dismiss 层。菜单项 hover 使用即时状态，快速 hover 不会等待颜色动画拖尾。

### dropdown

```cpp
components::dropdown(ui, "theme.dropdown")
    .items({"Dark", "Light", "System"})
    .selected(themeIndex)
    .open(dropdownOpen)
    .placeholder("Theme")
    .onOpenChange([&](bool value) {
        dropdownOpen = value;
    })
    .onChange([&](int index) {
        themeIndex = index;
    })
    .build();
```

支持 `size`、`items`、`selected`、`bind`、`placeholder`、`defaultOpen`、`open`、`bindOpen`、`openUp`、`itemHeight`、`style`、`theme`、`transition`、`zIndex`、`popupZIndex`、`onChange`、`onOpenChange`。

未提供 `onOpenChange` 时，dropdown 按自身 ID 在 UI 状态中保留开合值，点击字段切换，选择选项后关闭；`.defaultOpen(value)` 或 `.open(value)` 在首次创建内部状态时作为初始值。提供 `onOpenChange`（包括 `.bindOpen(signal)`）时转为受控模式，由调用方回写下一次 `open` 值。字段根节点只占字段高度，弹层不参与布局；外部按下关闭弹层且继续送达目标，已转移到外部输入框的有效焦点会保留。

默认弹层向下展开；靠近窗口底部时可显式使用 `.openUp()` 让弹层向上展开，折叠动画锚点同步翻转。该选项不自动判断可用空间，也不会穿透祖先 `.clip()`；被裁剪时应将 dropdown 放入未裁剪的 overlay 容器。层级规则见[桌面指南](desktop-ui.md#dropdown-与弹层)。

### datePicker / timePicker / colorPicker

这三个 picker 都是受控组件，命名使用 lowerCamelCase。页面传入当前值和 `open`，组件通过 `onChange` / `onOpenChange` 回写 next state。

picker 现在和 `dialog` 一样绘制全屏 overlay + 居中面板，适合放在页面根级 compose 末尾，避免被滚动容器或 `.clip()` 裁剪。触发入口可以用 `button` 或自定义字段单独绘制。

面板打开后会维护组件内部 draft：日期/时间轮盘、滚轮、颜色 slider、预设色块都只更新面板内预览，不会立即改变页面状态。点击 `Done` 才触发 `onChange` 提交 draft；点击遮罩只关闭，不提交。

日期和时间轮盘的选项会按离选中行的距离做透视式视觉衰减：选中项保持正面和满透明，邻近项逐步降低透明度、纵向压缩并向中心收拢。这个效果使用 Text transform 和 opacity 实现，不改变 picker 的选值逻辑。

```cpp
components::datePicker(ui, "profile.date")
    .theme(tokens)
    .screen(screen.width, screen.height)
    .size(420.0f, 270.0f)
    .date(year, month, day)
    .open(dateOpen)
    .onOpenChange([&](bool open) {
        dateOpen = open;
    })
    .onChange([&](int nextYear, int nextMonth, int nextDay) {
        year = nextYear;
        month = nextMonth;
        day = nextDay;
    })
    .build();

components::timePicker(ui, "profile.time")
    .theme(tokens)
    .screen(screen.width, screen.height)
    .size(330.0f, 264.0f)
    .time(hour, minute)
    .minuteStep(5)
    .open(timeOpen)
    .onOpenChange([&](bool open) {
        timeOpen = open;
    })
    .onChange([&](int nextHour, int nextMinute) {
        hour = nextHour;
        minute = nextMinute;
    })
    .build();

components::colorPicker(ui, "profile.color")
    .theme(tokens)
    .screen(screen.width, screen.height)
    .size(420.0f, 320.0f)
    .value(accent)
    .open(colorOpen)
    .onOpenChange([&](bool open) {
        colorOpen = open;
    })
    .onChange([&](eui::Color value) {
        accent = value;
    })
    .build();
```

`datePicker` 支持 `open`、`screen`、`size(panelWidth, panelHeight)`、`date(year, month, day)`、`style`、`theme`、`transition`、`zIndex`、`onChange`、`onOpenChange`。年份范围是 `1900 - 2200`，月份和日期会按闰年和当月天数修正，`onChange` 只在 `Done` 时触发。

`timePicker` 支持 `open`、`screen`、`size(panelWidth, panelHeight)`、`time(hour, minute)`、`minuteStep`、`style`、`theme`、`transition`、`zIndex`、`onChange`、`onOpenChange`。内部显示 12 小时轮盘，回调仍返回 `0 - 23` 的小时和 `0 - 59` 的分钟，`onChange` 只在 `Done` 时触发。

`colorPicker` 支持 `open`、`screen`、`size(panelWidth, panelHeight)`、`value(eui::Color)`、`colors(std::vector<eui::Color>)`、`style`、`theme`、`transition`、`zIndex`、`onChange`、`onOpenChange`。颜色 alpha 会按 `1.0f` 处理，面板里提供 RGB slider 和预设色块，`onChange` 只在 `Done` 时触发。

picker 的拖动、滚轮和 slider 交互只捕获 Loader scope 下的 draft / drag state，不捕获临时 builder 指针；外部 `onChange` 只在 `Done` 的命中区触发。

## 数据展示

### dataTable

表体默认按固定行高虚拟化。大数据使用 `.data(shared_ptr<const DataTableRows>, revision)`，原地修改数据后递增 revision，compose 期间不可并发写入。`.rows(...)` 仍适合小表格；每次调用会建立新数据源。

点击列头切换升降序，也可 `.sort(column, descending)` 受控排序并配合 `.onSort(...)` 更新页面状态。默认稳定字典排序，`.numericSort()` 启用数值比较；`.filter("keyword")` 对所有单元格进行区分大小写的子串匹配。排序和筛选只修改索引，`.onRowClick(...)` 返回原始数据行号。

`.columnWidths({180, 120})` 设置相对列宽并适配表格宽度；拖动列边界调整相邻列，键盘聚焦边界后左右方向键每次调整 8 个逻辑像素。`.minColumnWidth(40)` 设置最小值，窄窗口下按可用空间收缩；`.resizable(false)`、`.sortable(false)` 可关闭交互。受控列宽使用 `.onColumnWidthsChange(...)` 保存并回传最新列宽。

```cpp
components::dataTable(ui, "metrics.table")
    .size(420.0f, 174.0f)
    .columns({"Name", "Status", "Value"})
    .rows({
        {"Cache", "Ready", "94%"},
        {"Render", "Idle", "12ms"},
        {"Network", "Online", "32ms"},
    })
    .theme(tokens)
    .build();
```

支持 `size`、`columns`、`rows`、`data`、`filter`、`sort`、`numericSort`、`columnWidths`、`rowKey`、`selectionMode`、`bindSelection`、`selectedKeys`、`onSelectionChange`、`onRowClick`、`style`、`theme`、`transition`。

`.data<T>(sharedRows, columns, revision)` 支持业务对象与列 getter。数据、getter 或 key 规则改变时递增 revision；业务 key 必须唯一。默认不选择行，`bindSelection` 默认启用单选，也可显式启用多选。焦点跟随业务 key；焦点行滚出已构建的虚拟窗口后清除焦点并保留选择，不会将焦点转给复用槽位的新行。完整示例与选择操作见[类型化表格与选择](desktop-ui.md#类型化表格与选择)。

表头与行底色绘制为外层圆角面板在对应区域的交集，边框最后绘制，滚动条在上下端留出圆角空间。圆角表格在滚动 offset 变化后重建可见槽位以固定视口边界，节点数仍由视口和 overscan 决定；不会为全部数据行创建节点。

### carousel

```cpp
components::carousel(ui, "hero.carousel")
    .size(720.0f, 260.0f)
    .items({
        {"assets/cover-a.jpg", "Cover A", "Subtitle A"},
        {"assets/cover-b.jpg", "Cover B", "Subtitle B"},
        {"assets/cover-c.jpg", "Cover C", "Subtitle C"},
    })
    .index(activeIndex)
    .cardWidthRatio(0.68f)
    .overlap(0.36f)
    .parallax(28.0f)
    .theme(tokens)
    .onChange([&](float next) {
        activeIndex = next;
    })
    .build();
```

支持 `size`、`items`、`index`、`cardWidthRatio`、`overlap`、`parallax`、`style`、`theme`、`transition`、`onChange`。`CarouselItem` 包含 `source`、`title`、`subtitle`。组件内部使用 `mouseArea` 处理拖拽、滚轮和卡片点击，`onChange` 返回浮点 index，方便拖拽时做连续位置更新。

## 图表

三个图表都是通用组件，使用 DSL 图元绘制，不使用 SVG 图片。tooltip 由独立 `components::tooltip` 组件绘制，并通过 `hoverOpacityFrom(sourceId)` 绑定到对应数据点、柱或扇区。

本节通用图表适用于轻量展示和等间距实时采样。科学坐标轴、任意 X 坐标、复杂二维图、三维及体数据由独立的[科学绘图模块](modules.md#科学绘图)提供，应用需显式链接 `eui::module_plot`。

### lineChart

实时数据使用 `.data(shared_ptr<const std::vector<float>>, revision).range(min, max)`，按等间距采样绘制。原地更新数据后递增 revision，compose 期间不可并发写入；`.visibleRange(first, last)` 限定半开采样区间。也可 `.values(...).realtime()`，但每次会复制/重建源数据。

实时模式采用线性折线，每个横向逻辑像素桶保留首、最小、最大、尾采样并按原顺序输出，点数最多约为绘图区宽度的 4 倍。NaN/Inf 所在的桶断开路径，因此不会连接缺失数据两侧；缺失桶内的有效采样也会被省略。范围外的值裁到范围边界，空数据不绘线，单点绘圆点。

整条折线只占一个 Polygon Runtime 节点，线段复用 OpenGL/Vulkan 的圆角矩形批次；实际 GPU 提交次数由后端批次容量决定。实时模式省略逐点动画、标签和 Tooltip，原有 `.values(...).labels(...)` 展示模式保留。详细测量见 [数据工具验证记录](../internal/validation/2026-11-12-data-tools.md)，交互示例为 `data_tools_viewer`。

```cpp
components::lineChart(ui, "usage.line")
    .size(206.0f, 236.0f)
    .title("Usage")
    .values({0.18f, 0.32f, 0.48f, 0.42f, 0.72f, 0.64f})
    .labels({"Jan", "Feb", "Mar", "Apr", "May", "Jun"})
    .style(components::LineStyle::Curve)
    .theme(tokens)
    .build();
```

支持 `size`、`title`、`values`、`labels`、`range`、`style`、`theme`、`transition`。普通展示和实时模式均应用 `range(min, max)`，默认 `[0, 1]`。横轴根据文字实测宽度保留可容纳的标签，优先保留首尾；省略标签不减少数据点。未指定标签时，六点示例沿用 Jan–Jun，其他数量使用采样序号。

线型用 `.style(components::LineStyle::Linear / Curve / Step)` 设置；折线段会生成 capsule polygon，并走 polygon shader 边缘抗锯齿；点是单层交互圆。默认值域的 Tooltip 显示百分比，自定义值域显示原始数值。

### barChart

```cpp
components::barChart(ui, "usage.bar")
    .size(206.0f, 236.0f)
    .title("Volume")
    .values({0.92f, 0.36f, 0.68f, 0.52f})
    .labels({"D1", "D2", "D3", "D4"})
    .theme(tokens)
    .build();
```

支持 `size`、`title`、`values`、`labels`、`colors`、`style`、`theme`、`transition`。每根柱子独立 hover，tooltip 锚点位于柱顶。

### pieChart

```cpp
components::pieChart(ui, "usage.pie")
    .size(206.0f, 236.0f)
    .title("Share")
    .values({42.0f, 24.0f, 18.0f, 16.0f})
    .labels({"Blue", "Green", "Orange", "Pink"})
    .theme(tokens)
    .build();
```

支持 `size`、`title`、`values`、`labels`、`colors`、`style`、`theme`、`transition`。扇区使用 core 的 `polygon` 图元绘制，边缘由独立 polygon shader 抗锯齿；负数按 `0` 处理，显示值按总和归一化为百分比。

## 当前限制

- DSL 已提供 `ui.loader(...).destroyOnHide()` / `.keepAlive()` 和 `ui.state<T>(id)` 作为实例状态基础；组件私有交互态应接入 `ui.state`，由当前页面和 Loader scope 管理生命周期。
- `scroll` 只负责 offset 控制，不是完整 ScrollArea；需要自动测量内容时应优先用 `scrollView`。
- `input` 会在控件内自绘 IME 预编辑组合串，并继续使用系统 IME 候选窗口。
- `lineChart` 支持 `range(min, max)` 和等间距实时采样。若需要任意 X 坐标、科学坐标轴或三维绘图，使用[科学绘图模块](modules.md#科学绘图)。
- `dialog`、`toast`、`contextMenu`、`datePicker`、`timePicker`、`colorPicker` 需要页面传入 open/visible 状态。Dropdown 支持内部开关状态，也可通过 `bindOpen` 或 `open + onOpenChange` 受控；MenuBar 内部保存展开路径。
- 容器 transform 会继承到组件内部子树渲染，包含 2D transform 和 2.5D 透视投影；默认 hit-test 仍按布局矩形计算，组件确实需要跟随视觉变换时可在内部元素上开启 `.transformedHitTest()`。
- Runtime 按绘制顺序从最上层往下命中 interactive 元素，同一位置只会触发最上层交互层；focus 命中会被上层 interactive blocker 阻断。
- Runtime 对复杂嵌套滚动、圆角 clip 和事件冒泡的支持有限，不能按完整的嵌套滚动与事件传播模型使用。

## 写新组件时的底线

```cpp
class CounterButtonBuilder {
    struct CounterButtonState {
        int clicks = 0;
    };

public:
    CounterButtonBuilder(eui::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~CounterButtonBuilder() noexcept(false) {
        if (buildCheck_.automatic()) build();
    }
    void cancel() { buildCheck_.start(); }

    CounterButtonBuilder& size(float width, float height) {
        width_ = width;
        height_ = height;
        return *this;
    }

    CounterButtonBuilder& text(std::string value) {
        text_ = std::move(value);
        return *this;
    }

    CounterButtonBuilder& onClick(std::function<void(int)> callback) {
        onClick_ = std::move(callback);
        return *this;
    }

    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        CounterButtonState& state = ui_.state<CounterButtonState>(id_ + ".state");
        const float w = std::max(1.0f, width_);
        const float h = std::max(1.0f, height_);

        ui_.stack(id_)
            .size(w, h)
            .visualStateFrom(id_ + ".hit", 0.965f)
            .content([&] {
                ui_.rect(id_ + ".hit")
                    .size(w, h)
                    .states(normal_, hover_, pressed_)
                    .radius(std::min(12.0f, h * 0.5f))
                    .onClick([&state, callback = onClick_] {
                        ++state.clicks;
                        if (callback) {
                            callback(state.clicks);
                        }
                    })
                    .build();

                ui_.text(id_ + ".label")
                    .size(w, h)
                    .text(text_ + " " + std::to_string(state.clicks))
                    .fontSize(15.0f)
                    .lineHeight(19.0f)
                    .color({0.94f, 0.96f, 1.0f, 1.0f})
                    .horizontalAlign(eui::HorizontalAlign::Center)
                    .verticalAlign(eui::VerticalAlign::Center)
                    .build();
            })
            .build();
    }

private:
    eui::Ui& ui_;
    std::string id_;
    decltype(ui_.componentBuild()) buildCheck_ = ui_.componentBuild();
    std::string text_ = "Clicks";
    std::function<void(int)> onClick_;
    float width_ = 160.0f;
    float height_ = 42.0f;
    eui::Color normal_{0.12f, 0.14f, 0.18f, 1.0f};
    eui::Color hover_{0.16f, 0.18f, 0.24f, 1.0f};
    eui::Color pressed_{0.10f, 0.12f, 0.16f, 1.0f};
};

inline CounterButtonBuilder counterButton(eui::Ui& ui, const std::string& id) {
    return CounterButtonBuilder(ui, id);
}
```

使用方式：

```cpp
counterButton(ui, "demo.counter")
    .size(180.0f, 44.0f)
    .text("Counter")
    .onClick([](int clicks) {
        // 业务层只接收事件，不负责释放组件内部 click state。
    });
```

重点：

- 组件只是 DSL 组合。视觉、交互和动画都声明到 DSL 树上，由 Runtime 统一执行。
- 组件内部交互态使用 `ui.state<T>(id)`，不要写组件级 `static unordered_map`。
- 页面业务状态仍由页面持有，例如 `open`、`selected`、`checked`、输入文本和数据源。
- 组件 id 必须稳定，内部子节点使用 `id_ + ".name"`，避免和同级组件互相污染。
- 组件放进 Loader 后不需要自己处理生命周期：`destroyOnHide` 会释放 `ui.state`，`keepAlive` 会保留。
