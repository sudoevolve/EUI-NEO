# DSL 设计与当前实现

在 `app::compose` 中声明节点、样式和回调。Runtime 根据节点 ID 维护布局、交互、动画和渲染资源。完整应用可参考 [eui_demo](../../examples/eui_demo.cpp)。

## 核心元素

```cpp
enum class ElementKind {
    Row,
    Column,
    Stack,
    Flow,
    Rect,
    Polygon,
    Text,
    Image,
    Svg,
    Shadertoy
};
```

- `Row`：横向布局容器。
- `Column`：纵向布局容器。
- `Stack`：叠放布局容器。
- `Flow`：横向流式布局容器，空间不足时自动换行。
- `Rect`：基础视觉图元，支持颜色、渐变、圆角、边框、阴影、透明度、blur、transform、hover/pressed 状态。
- `Polygon`：多边形图元，支持点集、圆角、颜色、透明度、transform 和 hover/pressed 状态；当前图表 tooltip 指针和 pieChart 扇区都基于它。
- `Text`：文本图元，支持字体、字号、颜色、换行、行高、对齐、透明度和 transform。
- `Image`：图片图元，支持本地图片、网络图片、本地 SVG、Bing daily、cover/contain/stretch。
- `Svg`：内联 SVG 图元，通过 `ui.svg(...).source(svgMarkup)` 声明并复用 Image 的布局、动画和渲染路径。
- `Shadertoy` 在指定区域运行着色器，可调整离屏分辨率和时间倍率，详见 [Shadertoy 指南](shadertoy.md)。

组件不进入 core 枚举。组件层只是组合 DSL 图元，例如 `components::button(ui, id)` 内部使用 `Stack + Rect + Row + Text`。

## App 入口

DSL app 推荐只实现：

```cpp
#include "eui_neo.h"

namespace app {

const DslAppConfig& dslAppConfig();
void compose(eui::Ui& ui, const eui::Screen& screen);

} // namespace app
```

`include/eui/dsl_app.h` 已封装：

- initialize
- update
- isAnimating
- render
- shutdown
- app::async 后台任务
- 按屏幕刷新率主动节流
- 无动画时等待事件休眠

`DslAppConfig` 推荐使用链式写法，配置项名会直接写在调用里。它也支持为单个 app 覆盖默认字体：

```cpp
static const DslAppConfig config = DslAppConfig{}
    .title("Clock")
    .pageId("clock")
    .clearColor({0.965f, 0.966f, 0.970f, 1.0f})
    .windowSize(1600, 1080)
    .uiScale(1.25f)
    .fps(90.0)
    .textFont("YouSheBiaoTiHei-2.ttf");
```

窗口创建参数也可以直接在 `DslAppConfig` 中设置：

```cpp
static const DslAppConfig config = DslAppConfig{}
    .windowSize(1280, 800)
    .windowPosition(120, 80) // 不调用时默认居中
    .minWindowSize(800, 500)
    .maxWindowSize(1920, 1200)
    .resizable(true)
    .highDpi(true)
    .decorated(true)
    .transparent(false)
    .alwaysOnTop(false)
    .maximized(false)
    .debugTitleInterval(1.0)
    .showDebugStatsInTitle(true)
    .showDebugOverlay(true)
    .onDebugOverlay([](eui::Ui& ui, const eui::Screen& screen) {
        components::layoutDebugOverlay(ui, "debug.bounds", screen.width, screen.height, 8.0f, "debug");
    });
```

`minWindowSize` 和 `maxWindowSize` 中的 `0` 表示对应方向不限制；窗口尺寸约束由 GLFW/SDL2 后端执行。`centerWindow()` 会清除显式位置并恢复居中。`highDpi` 在 SDL2 中控制 `SDL_WINDOW_ALLOW_HIGHDPI`；GLFW 的 DPI 感知由其初始化阶段按平台设置，是进程级行为，不能安全地按单个窗口关闭。全屏和 VSync 不属于 `DslAppConfig`，它们会改变平台窗口或渲染后端生命周期，应通过专用平台/渲染配置处理。

主窗口 `DslAppConfig` 和子窗口 `DslWindowConfig` 都支持 `.logicalWindowSize(width, height)`，以 compose 逻辑单位指定初始客户区尺寸，并按 DPI 与 uiScale 换算。原有 `.windowSize(...)` 使用原生窗口单位并切回原生模式；单独设置 width/height 保持当前模式。窗口位置及最小/最大尺寸仍为原生单位，布局应读取实际 `screen.width/height`。示例见[桌面尺寸与布局](desktop-ui.md#尺寸与布局)。

`.transparent(true)` 与 `decorated` 同属创建期窗口属性：GLFW 后端以 `GLFW_TRANSPARENT_FRAMEBUFFER` 请求带 alpha 的 framebuffer，Vulkan 后端据此选择受支持的 composite-alpha 模式，用于无边框自绘圆角窗口。平台是否真的授予以 `eui::window::framebufferTransparent(window)` 为准（SDL2 后端不支持；X11 无合成器时会拒绝）。启用后应用应把 `clearColor` 的 alpha 设为 0，并自绘圆角根表面；未启用时行为与从前逐像素一致。

`showDebugStatsInTitle` 控制标题中的 FPS、CPU/GPU 和渲染统计，`debugTitleInterval` 指定刷新间隔，单位为秒。`showDebugOverlay` 启用且已注册 `onDebugOverlay` 时，主窗口在页面组合后绘制自定义调试层，输入后需要重组时会执行整页组合。未设置回调时，单独打开开关不会绘制覆盖层。Debug 构建默认开启标题统计和覆盖层开关，Release 默认关闭。

F12 [布局检查器](layout.md#布局调试器)与标题统计和调试覆盖层独立。Debug 和 Release 都默认将 F12 作为普通按键分发。需要检查布局时，在主窗口 `DslAppConfig` 或对应子窗口 `DslWindowConfig` 中显式设置 `.layoutInspector(true)`。

`DslAppConfig` 的标题、页面 ID、图标和字体路径、托盘文本与图标路径都由配置对象以 `std::string` 持有。setter 可以安全接收局部或临时 `std::string`；调用返回后不会保留调用方字符串的指针。

`.onStart(callback)` 在主窗口和 RenderBackend 创建成功、Runtime 初始化后、首次 `compose()` 前，
于 UI/渲染线程调用一次。适合初始化依赖当前图形设备的应用资源或启动生产者；重复 initialize
不会重复调用，完成一次 shutdown 后重新初始化会再次调用。回调必须不抛异常，并由应用在部分初始化
失败时自行安全清理；`onShutdown` 同样必须容忍资源尚未创建。

`.onShutdown(callback)` 在 UI/渲染线程、主窗口 Runtime 和 GPU 设备销毁前调用，供应用停止自己的
后台生产者并释放所持有的外部 GPU 图像引用。回调也可能在应用初始化失败的清理路径执行，
必须容忍资源尚未创建，不应抛异常。参见 [外部 GPU 图像的生命周期](dynamic-textures.md)。

托盘后台运行默认关闭。要让主窗口关闭后驻留托盘，在 `DslAppConfig` 中调用 `.tray(true)`。托盘可用且没有子窗口时，关闭主窗口会隐藏到托盘。最小化不会触发这条路径。配置和平台依赖见[系统托盘](platform.md#系统托盘)。

不设置 `.textFont(...)` 时使用 `core/render/text.cpp` 里的全局默认文本字体；不设置 `.iconFont(...)` 时使用全局默认图标字体。默认字体优先从可执行文件旁的 `assets/`、工作目录 `assets/`、上级运行目录 `assets/` 查找；找不到内置字体资源时会回退到平台系统字体，避免单 exe 漏带 assets 后普通文本整段不可见。

## 颜色

所有接收 `eui::Color`（即 `core::Color`）的接口均可直接使用 HEX 字符串，原有浮点 RGBA 写法继续可用：

```cpp
ui.rect("panel").color("#1E293B").border(1.0f, "#38BDF880").build();
ui.text("label").color("#FFF").text("Hello").build();
components::button(ui, "save").colors("#2563EB", "#3B82F6", "#1D4ED8").build();
eui::Color accent = "#38BDF8";
eui::Color original{0.2f, 0.4f, 0.6f, 1.0f};
auto rgb = eui::Color::fromHex(0x336699u);
auto rgba = eui::Color::fromHexRgba(0x33669980u);
```

支持 `const char*`、`std::string`、`std::string_view`；解析时复制颜色数值，不保留字符串引用。

| 格式 | 示例 | 说明 |
| --- | --- | --- |
| `#RGB` | `#369` | 等同 `#336699`，不透明 |
| `#RGBA` | `#3698` | 等同 `#33669988` |
| `#RRGGBB` | `#336699` | 不透明 |
| `#RRGGBBAA` | `#33669980` | alpha 在末尾，`80` 表示 128/255 |

HEX 不区分大小写，必须包含 `#`，不接受额外空白。隐式构造和 `Color::fromHex(string)` 遇到非法字符串时返回透明黑；外部配置建议先校验，失败时保留原值：

```cpp
eui::Color color = "#38BDF8";
if (!eui::Color::tryFromHex(userInput, color)) {
    // 提示颜色格式无效，color 保持不变。
}
```

数值 HEX 必须显式使用 `fromHex(0xRRGGBB)` 或 `fromHexRgba(0xRRGGBBAA)`，以避免带前导零的数值产生 alpha 歧义。`Color` 仍由四个 float 组成、支持普通 RGBA 列表初始化；新增构造函数后不再是 aggregate，不支持 C++20 指定成员初始化（如 `{.r = ...}`）。

## 布局 DSL

容器：

```cpp
ui.row("toolbar");
ui.column("content");
ui.stack("root");
ui.flow("tags");
```

`.content(...)` 在声明时同步添加子节点。需要独立刷新的顶层布局可用 `.reactiveContent(...)`，在回调里读取 `Signal`。具体的更新范围和回调生命周期见[状态模型](state.md)。

通用布局属性：

```cpp
.x(value)
.y(value)
.position(x, y)
.width(value)
.height(value)
.size(width, height)
.fill()
.wrapContent()
.margin(value)
.margin(horizontal, vertical)
.margin(left, top, right, bottom)
.gap(value)
.justifyContent(eui::Align::CENTER)
.alignItems(eui::Align::CENTER)
.align(eui::Align::CENTER, eui::Align::CENTER)
.ignoreLayout()
.zIndex(value)
.clip()
```

`.zIndex(...)` 影响绘制顺序和 topmost hit-test，不参与布局计算。同级按子树最大 zIndex 稳定排序；`.stackingContext()` 可隔离内部层级，使外部只按该节点自身 zIndex 排序。`.clip()` 裁剪自己和子树的绘制与命中区域。桌面应用的逻辑窗口尺寸、表单和弹层组合见[桌面 UI 指南](desktop-ui.md)。

`Row / Column` 的主轴 flex 分配会先用自身 fixed / fill 结果约束 inner size，再把结果作为子项测量约束；fixed、wrapContent 和 fill 子项都可以显式参与 grow / shrink，默认 `flexShrink` 为 0，避免固定尺寸控件被意外压扁。`Stack` 会用自身最终 inner size 重新测量 fill 子项，适合普通叠放背景层；`Stack.wrapContent()` 会把子项正向 x/y 偏移计入包裹尺寸，负向偏移仍视为向外溢出。

`.ignoreLayout()` 用于装饰背景、调试框等不应该占据布局流的覆盖层。它仍会渲染、仍遵守 zIndex / hit-test，但不参与父容器 measure、gap、Row / Column / Flow 排列，也不会撑开 wrapContent 或 scrollView 内容高度。不要用 `z(-1)` 代替 `.ignoreLayout()`；zIndex 只表达绘制层级，不表达布局语义。

## Loader 与实例状态

`loader` 是 DSL 级生命周期 scope，不是可视图元。它用于按 `active` 动态挂载一段 UI 子树，并决定这段子树隐藏时是否释放实例状态。

```cpp
ui.loader("settings.loader")
    .active(showSettings)
    .destroyOnHide()
    .content([&] {
        settingsPage.compose(ui, width, height);
    })
    .build();

ui.loader("editor.loader")
    .active(showEditor)
    .keepAlive()
    .content([&] {
        editorPage.compose(ui, width, height);
    })
    .build();
```

模式：

- `destroyOnHide()` 在执行 `.active(false).content(...)` 时跳过内容并释放这个 Loader 作用域下的实例状态。如果直接省略整段 Loader 声明，隐藏逻辑不会执行。
- `keepAlive()`：`active(false)` 时不 compose 内容，但保留该 loader scope 下的实例状态，下一次 active 后恢复。

Loader 内部会给内容 id 增加 scope 前缀，避免不同 loader 中的同名元素和实例状态相互串扰。组件作者可以用 `ui.state<T>(id)` 存放纯交互状态；状态 key 会自动包含当前 `pageId` 和 loader scope。

```cpp
struct CounterState {
    int value = 0;
};

ui.loader("counter.loader")
    .active(showCounter)
    .keepAlive()
    .content([&] {
        CounterState& state = ui.state<CounterState>("counter");
        ui.text("value")
            .text(std::to_string(state.value))
            .build();
    })
    .build();
```

组件内部的纯交互状态应统一走 `ui.state<T>(id)`，不要再使用组件级静态 `id -> state` 表。当前已接入该模型的状态包括 `input`、`mouseArea`、`carousel`、`datePicker`、`timePicker`、`colorPicker`、`pieChart`、`workshop::heartSwitch` 和 `workshop::neumorphicButton`。

## 通用交互 DSL

`Row / Column / Stack / Flow / Rect / Polygon / Text / Image / Svg / Shadertoy` 共享以下交互方法。

```cpp
.interactive(true)
.disabled(false)
.cursor(eui::CursorShape::Hand)
.hitTestMode(eui::dsl::HitTestMode::Transformed)
.transformedHitTest()
.onClick(callback)
.onPress(callback)
.onRelease(callback)
.onMove(callback)
.onContextMenu(callback)
.onHover(callback)
.focusable()
.onFocusChanged(callback)
.onKeyEvent(callback)
.onTextInput(callback)
.onScroll(callback)
.onDrag(callback)
.onGesture(callback)
.onFileDrop(callback)
```

`.onClick(...)` 会自动开启 interactive，并把 cursor 设置为手型。Runtime 会做 topmost hit-test、按下捕获、点击判定和回调派发。命中测试按实际绘制顺序从最上层往下找，同一位置只会选中第一个命中的 interactive 元素；`zIndex` 越高越靠上，同级同 z 时后声明的元素更靠上。默认命中使用布局矩形；需要旋转、缩放或 2.5D 投影后的视觉区域参与命中时，用 `.hitTestMode(eui::dsl::HitTestMode::Transformed)` 或 `.transformedHitTest()`。`HitTestMode::Layout` 是默认布局命中，`Transformed` 会按当前投影矩阵反算命中，`None` 表示该元素自身不参与命中。

focus 命中也遵守同样的 topmost 顺序。鼠标按下时，如果最上层命中的是 focusable 元素，就聚焦它；如果最上层命中的是非 focusable 的 interactive 元素，例如 sidebar scrim、modal panel 背景或透明 hit rect，Runtime 会停止向下查找并清空焦点，避免点击穿透到底层输入框。

底层 DSL 的 `onPress/onRelease/onMove/onDrag/onScroll` 回调直接使用 Runtime 原始事件。交互默认只接受左键；`.acceptedButtons(eui::PointerButton::Middle | eui::PointerButton::Right)` 可显式启用中键/右键，`DragEvent::button` 标识拥有捕获的按钮。`onMove` 只在元素是当前 topmost hover 目标且指针移动或刚进入 hover 时派发。纯视觉、高频 pointer-follow transform 应优先用 Runtime binding，例如 `.runtimePointerTransformFrom(...)` / `.runtimePointerTiltFrom(...)`，避免每次 mouse move 触发组件状态写入和 compose。普通按钮或菜单项等简单点击直接绑定可视图元；页面或组件需要 tap、拖拽阈值、滚轮步进、局部坐标、进入/离开 hover 时，再使用组件层的 `components::mouseArea(ui, id)`。

`onKeyEvent(const eui::KeyEvent&)` 与 `onTextInput(const eui::TextInputEvent&)` 相互独立。前者接收逻辑键、`Press/Repeat/Release`、scan code 和原始修饰键并返回是否消费；后者只处理文字、粘贴和 IME。焦点元素未消费的按键会进入 `DslAppConfig::onKeyEvent` 或子窗口的 `DslWindowConfig::onKeyEvent`。

示例：

```cpp
ui.text("github.link")
    .size(260.0f, 34.0f)
    .text("GitHub")
    .color(accent)
    .onClick([] {
        eui::platform::openUrl("https://github.com/sudoevolve/EUI-NEO");
    })
    .build();
```

## Rect DSL

```cpp
ui.rect("card")
    .size(360.0f, 260.0f)
    .color({0.10f, 0.12f, 0.16f, 1.0f})
    .radius(18.0f)
    .border(1.0f, {0.23f, 0.29f, 0.38f, 1.0f})
    .shadow(26.0f, 0.0f, 8.0f, {0.0f, 0.0f, 0.0f, 0.26f})
    .insetShadow(12.0f, 4.0f, 4.0f, {0.0f, 0.0f, 0.0f, 0.22f})
    .transition(0.2f, eui::Ease::OutCubic)
    .build();
```

Rect 支持：

```cpp
.color(...)
.gradient(...)
.radius(...)
.border(...)
.shadow(...)
.insetShadow(...)
.blur(...)
.opacity(...)
.translate(...)
.translate3d(...)
.translateX(...)
.translateY(...)
.translateZ(...)
.scale(...)
.rotate(...)
.rotateX(...)
.rotateY(...)
.rotateZ(...)
.rotate(...)
.perspective(...)
.transformOrigin(...)
.states(normal, hover, pressed)
```

`.states(normal, hover, pressed)` 是 Rect 专用的 hover / pressed 视觉状态，会开启交互并由 Runtime 维护 blend。

单独设置 `.hoverColor(...)` 时，未指定的按下色沿用悬停色；单独设置 `.pressedColor(...)` 时，未指定的悬停色沿用普通填充色。回退颜色随最终 `.color(...)` 更新，与调用顺序无关。需要三态分别配色时使用 `.states(...)`。

`.shadow(...)` 绘制圆角外阴影，会扩大元素的 visual dirty rect。`.insetShadow(...)` 绘制裁剪在圆角内部的内阴影，不扩大 visual rect，适合拟态按压、内凹面板、输入框内侧暗边等效果。两者都是单阴影字段；需要多重阴影时，叠多个透明 `rect` 图层，每层使用稳定 id。

## Text DSL

`.size(width, height)` 设置布局框，默认允许文字溢出。用 `.overflow(eui::overflow::Ellipsis)` 显示尾部省略号：

```cpp
ui.text("summary")
    .size(200.0f, 32.0f)
    .text("这段文字的实际长度可能超过设置的宽度")
    .fontSize(18.0f)
    .wrap(false)
    .maxLines(1)
    .overflow(eui::overflow::Ellipsis)
    .build();
```

| 设置 | 行为 |
| --- | --- |
| `.overflow(eui::overflow::Visible)` | 默认值，允许绘制超出布局框 |
| `.overflow(eui::overflow::Clip)` | 裁剪到文本区域，边缘可能切到半个字 |
| `.overflow(eui::overflow::Ellipsis)` | 在放不下的行尾添加 `…`，为省略号预留宽度 |
| `.maxLines(n)` | 最多显示 n 行；0 表示不限行，不会自动开启换行 |
| `.wrap()` | 按布局分配的可用宽度换行，并重新测量包裹高度 |

两行摘要：

```cpp
ui.text("description")
    .width(240.0f)
    .text(description)
    .wrap()
    .maxLines(2)
    .overflow(eui::overflow::Ellipsis)
    .build();
```

省略与换行需要有限宽度，可以来自 `.width(...)`、`.size(...)`、父布局分配的 fill/flex 空间或 `.maxWidth(...)`。`.maxWidth(...)` 指定文本排版宽度；有布局宽度时，两者取较小值。Clip / Ellipsis 也受布局高度限制；高度不足一行或宽度小于省略号时，仍按区域硬裁剪。`.clip()` 是通用的自身及子树裁剪开关，可与文本 overflow 独立使用。

截断只影响显示，原始字符串和语义文本保留完整。换行与省略不会拆开 UTF-8 编码、组合音标、变体选择符或常见 emoji ZWJ、肤色和旗帜序列；当前排版器不提供完整 Unicode 字素分段和双向文字塑形。底层 `TextPrimitive::isTruncated()` 可查询是否因宽度或行数限制隐藏了内容。

运行 `text_overflow` 示例可拖动滑块比较三种模式与两行摘要；Gallery 的 Style 页也提供裁剪、省略和多行样例。

```cpp
ui.text("title")
    .size(420.0f, 48.0f)
    .text("EUI Gallery")
    .fontFamily("YouSheBiaoTiHei")
    .fontSize(38.0f)
    .lineHeight(44.0f)
    .color({0.94f, 0.97f, 1.0f, 1.0f})
    .horizontalAlign(eui::HorizontalAlign::Center)
    .verticalAlign(eui::VerticalAlign::Center)
    .build();
```

Text 支持：

```cpp
.text(...)
.icon(codepoint)
.fontFamily(...)
.fontSize(...)
.fontWeight(...)
.color(...)
.opacity(...)
.translate(...)
.translate3d(...)
.translateX(...)
.translateY(...)
.translateZ(...)
.scale(...)
.rotate(...)
.rotateX(...)
.rotateY(...)
.rotateZ(...)
.rotate(...)
.perspective(...)
.transformOrigin(...)
.maxWidth(...)
.wrap(...)
.overflow(...)
.maxLines(...)
.horizontalAlign(...)
.verticalAlign(...)
.lineHeight(...)
```

`.icon(...)` 会自动使用图标字体；图标字体默认来自 `core/render/text.cpp`，也可以通过配置里的 `.iconFont(...)` 按 app 覆盖。找不到内置图标字体资源时会尝试平台 symbol/icon 字体兜底；但 FontAwesome 图标使用 FontAwesome 自己的 codepoint，系统字体不一定有兼容 glyph，发布包仍建议携带默认 `assets/` 或显式配置 `.iconFont(...)`。

底层文本使用 FreeType 渲染 glyph，并通过字体栈 fallback 选择覆盖字符的字体。`fontFamily("monospace")` 会选择跨平台等宽字体，`fontFamily("Emoji")` 会选择平台 emoji 字体；如果指定字体或内置 assets 字体加载失败，文本栈会继续尝试默认 UI 字体和系统字体兜底。需要精确光标位置或命中测试时，使用 `core::TextPrimitive::measureTextMetrics(...)` 获取 caret stops；返回的 `byteIndices` 是 UTF-8 byte offset，`caretX` 是对应的逻辑 x，和实际渲染使用同一套 fallback、emoji 缩放和 glyph advance。

Text 的 transform 作用在生成后的 glyph 顶点上，适合做滚轮、轻量缩放和旋转动效；默认命中测试仍按未 transform 的布局 frame 计算，需要跟随视觉变换时开启 `.transformedHitTest()`。

`ui.text(id)` 是标准文本入口。

## Image DSL

```cpp
ui.image("cover")
    .size(320.0f, 180.0f)
    .source("assets/icon.png")
    .cover()
    .radius(16.0f)
    .build();

ui.image("bing")
    .size(420.0f, 220.0f)
    .bingDaily(0, "zh-CN")
    .cover()
    .build();

ui.svg("heart.icon")
    .size(48.0f, 48.0f)
    .source(R"svg(<svg viewBox="0 0 24 24" xmlns="http://www.w3.org/2000/svg">
  <path fill="#ffffff" d="M12 21s-8-4.7-8-11a5 5 0 0 1 8-4 5 5 0 0 1 8 4c0 6.3-8 11-8 11z"/>
</svg>)svg")
    .tint({1.0f, 0.36f, 0.58f, 1.0f})
    .contain()
    .build();
```

Image 支持：

```cpp
.source(pathOrUrl)
.bingDaily(idx, mkt)
.svg(id).source(svgMarkup)
.fit(eui::ImageFit::Cover)
.cover()
.contain()
.stretch()
.radius(...)
.blur(...)
.opacity(...)
.tint(...)
.translate(...)
.translate3d(...)
.translateX(...)
.translateY(...)
.translateZ(...)
.scale(...)
.rotate(...)
.rotateX(...)
.rotateY(...)
.rotateZ(...)
.perspective(...)
.transformOrigin(...)
```

默认 fit 是 `Cover`，图片会适应裁剪，不会强行压缩变形。

图片 facade 还提供主题色采样 API，适合让按钮、卡片或控制条跟随当前图片变色：

```cpp
const eui::Color accent = eui::image::themeColor(
    "bing://daily?idx=0&mkt=zh-CN",
    {0.38f, 0.72f, 0.96f, 1.0f});
```

`themeColor(source, fallback)` 接受本地路径、`http/https` 图片 URL 和 `bing://daily?...` 源。图片未就绪或解码失败时返回 fallback；成功后返回底层缓存的采样主题色。

## Shadertoy DSL

Shadertoy 是后端无关的 `mainImage()` fragment 图元，使用固定四边形 vertex shader。
同一个 `ShaderToyGraph` 支持文件/inline source、EUI JSON、按顺序执行的多
Pass，以及四路 `sampler2D`。通道 kind 固定为
`ShaderToyChannel::image()`、`buffer()`、`self()`、`none()`；所有 Pass 使用同一
目标尺寸和固定 RGBA32F ping-pong feedback。图片采样固定为 linear/repeat，
Buffer/Self/None 固定为 linear/clamp。

`ShadertoyBuilder::resolutionScale()` 调整整个 graph 的离屏尺寸；
`timeScale()`、`paused()`、`resetKey()` 和 `onCompileError()` 管理时钟、暂停、
feedback 重置与结构化错误。builder 继承 `ShapeBuilderBase` 的布局、裁剪、圆角、
opacity、transform、交互和 dirty rect API。`fill()` 是布局填充，fragment 颜色仍由
`mainImage()` 输出；`rect` 是四边形几何，不是 vertex shader API。鼠标只在变换和
裁剪后的 Shadertoy 区域内更新，区域内开始的拖动会捕获到释放。

标准 uniform、自定义 uniform、JSON/schema、Vulkan 构建期 helper、feedback 和双后端
兼容矩阵见 [Shadertoy 底层图元](shadertoy.md)。Keyboard、Video、Sound、
Cubemap、Volume、动态纹理、可配置 sampler、每 Pass 格式/分辨率明确不属于当前范围，
也不是待办扩展。可执行示例
[`examples/shadertoy.cpp`](../../examples/shadertoy.cpp) 展示 inline Demo 与 Blackhole、
Fish 内置预设切换。

## Polygon DSL

```cpp
ui.polygon("slice")
    .size(120.0f, 120.0f)
    .points({
        {60.0f, 60.0f},
        {120.0f, 0.0f},
        {120.0f, 120.0f},
    })
    .color({0.22f, 0.50f, 0.88f, 1.0f})
    .build();
```

Polygon 支持：

```cpp
.points(...)
.point(x, y)
.clearPoints()
.radius(...)
.color(...)
.opacity(...)
.translate(...)
.translate3d(...)
.translateX(...)
.translateY(...)
.translateZ(...)
.scale(...)
.rotate(...)
.rotateX(...)
.rotateY(...)
.rotateZ(...)
.perspective(...)
.transformOrigin(...)
.states(normal, hover, pressed)
```

`radius(...)` 会对多边形顶点做圆润过渡，适合 tooltip 指针这类小三角形；命中测试会复用同一套圆角几何。渲染后端为 `Polygon` 使用独立 polygon shader，OpenGL 和 Vulkan 都按多边形边段计算覆盖率抗锯齿，不再借圆角矩形 shader 或 bounding box 填充。

## Transform / 2.5D DSL

Transform 是渲染阶段能力，不参与 measure / layout。所有可视元素和 `Row` / `Column` / `Stack` 容器都可以声明 transform，父容器 transform 会以投影矩阵继承到子树。

```cpp
ui.stack("flip.card")
    .size(220.0f, 132.0f)
    .rotateY(open ? 3.14159f : 0.0f)
    .perspective(520.0f)
    .transformOrigin(0.5f, 0.5f)
    .transition(0.42f, eui::Ease::OutBack)
    .animate(eui::AnimProperty::Transform)
    .content([&] {
        ui.rect("flip.card.bg")
            .size(220.0f, 132.0f)
            .radius(18.0f)
            .color({0.18f, 0.28f, 0.72f, 1.0f})
            .build();
    })
    .build();
```

2D API：

```cpp
.translate(x, y)
.translateX(x)
.translateY(y)
.scale(value)
.scale(x, y)
.rotate(radians)
.rotateZ(radians)
.rotate(radians)
.transformOrigin(xRatio, yRatio)
```

2.5D API：

```cpp
.translate3d(x, y, z)
.translateZ(z)
.rotateX(radians)
.rotateY(radians)
.perspective(distance)
```

`rotateX` / `rotateY` 会把元素所在平面投影回屏幕坐标；`perspective(distance)` 是透视距离，值越小透视越强，`0` 表示关闭透视。`translateZ` 只有配合 perspective 才会产生明显视觉缩放。当前不会启用真实 depth buffer，绘制顺序仍由 DSL 树顺序和 `zIndex` 决定；默认 hit-test 仍按未 transform 的布局 frame 计算，需要跟随视觉投影时开启 `.transformedHitTest()`。

## 动画 DSL

动画目标写在元素属性上，Runtime 负责从当前值插值到目标值：

```cpp
ui.rect("actor")
    .x(active ? 420.0f : 40.0f)
    .opacity(active ? 0.4f : 1.0f)
    .rotate(active ? 0.4f : 0.0f)
    .transition(0.42f, eui::Ease::OutBack)
    .animate(eui::AnimProperty::Frame |
             eui::AnimProperty::Opacity |
             eui::AnimProperty::Transform)
    .build();
```

Frame 动画需要显式 `.animate(eui::AnimProperty::Frame)`。窗口大小变化、页面切换导致的普通布局尺寸变化不会默认产生长宽动画。

容器 `Row` / `Column` / `Stack` / `Flow` 也支持 `opacity` 和 transform。Runtime 会把容器的 `translate`、`scale`、`rotate`、`rotateX`、`rotateY`、`translateZ`、`perspective`、`transformOrigin` 组合成投影矩阵并继承到子树，因此弹窗、下拉、菜单、卡片翻转和透视动画会作用到内部 Rect / Polygon / Text / Image / Svg。布局占位仍由未 transform 的逻辑 frame 决定。

### 布局 Frame 动画限制

`Frame` 动画只作用于可见叶子节点：`Rect`、`Text`、`Image`、`Svg` 和 `Polygon`。`Row`、`Column`、`Stack`、`Flow` 是布局容器，它们的逻辑 frame 改变会立即重新测量子树，不会自身执行长宽插值。

当任意祖先容器的目标 frame 改变时，Runtime 会让该子树的叶子 frame 同步到新的布局结果，避免插值期间出现错误的流式排版、命中区域、裁剪或滚动范围。因此，下面的写法不会得到预期的平滑展开：

```cpp
ui.stack("card")
    .size(width, expanded ? 238.0f : 148.0f)
    .content([&] {
        ui.rect("card.background")
            .fill()
            .transition(0.3f)
            .animate(eui::AnimProperty::Frame)
            .build();
    })
    .build();
```

需要平滑展开的面板、卡片或折叠内容，应保持外层布局容器的逻辑尺寸稳定，让可见叶子节点在其中独立插值：

```cpp
constexpr float maxHeight = 238.0f;
const float height = expanded ? maxHeight : 148.0f;
const float top = (maxHeight - height) * 0.5f;

ui.stack("card")
    .size(width, maxHeight) // 不随状态变化，避免祖先布局 snap
    .content([&] {
        ui.rect("card.background")
            .position(0.0f, top)
            .size(width, height)
            .transition(0.3f, eui::Ease::OutCubic)
            .animate(eui::AnimProperty::Frame)
            .build();
    })
    .build();
```

完整、可运行的参考实现见 `examples/animated_card.cpp`。它同时展示了 frame、transform、颜色、圆角、边框、阴影和透明度动画。

当前可动画属性：

- Rect：frame、color、opacity、radius、border、shadow、blur、transform。
- Text：frame、text color、opacity、transform。
- Image / Svg：frame、tint/color、opacity、radius、transform。
- Polygon：frame、color、opacity、transform。

## 组件写法

`ui.row(...)`、`ui.text(...)` 等原生工厂在调用时就创建节点。`components::button(...)` 这类复合组件会在链式声明结束时自动生成节点。命名构建器默认在离开作用域时逆序生成，如需控制顺序可调用 `.build()`，放弃本次声明可用 `.cancel()`。副本共享完成状态，具体规则见[组件什么时候生成](components.md#组件什么时候生成)。

常用组件如下，完整索引见[组件指南](components.md)。

- `components::panel(ui, id)`：返回套用 theme token 的 `RectBuilder`。
- `components::text(ui, id)`：返回套用 theme token 文本色的 `TextBuilder`。
- `components::image(ui, id)`：返回套用 theme token 的 `ImageBuilder`。
- `components::markdown(ui, id)`：基于 MD4C 解析 Markdown，在组件层组合 `Column / Row / Stack / Rect / Text` 显示 CommonMark 与启用的 MD4C 扩展。当前接入 MD4C 的 block/span/text 回调面：标题、段落、引用、无序/有序/任务列表、分隔线、fenced/indented code、HTML block、表格和表格对齐，以及 emphasis、strong、link/autolink、image、inline code、strikethrough、LaTeX math、wiki link、underline、inline HTML、entity、soft/hard break 等 inline 内容。inline code、链接、图片、math、wiki、HTML、删除线和下划线会在组件内部 line-box 排版中映射为可见文本、胶囊或装饰线；HTML/CSS 不执行，图片显示为占位文本。默认由 `EUI_ENABLE_MARKDOWN=ON` 启用；关闭后退化为纯文本段落。
- `components::mouseArea(ui, id)`：透明输入热区，封装 tap、press、release、hover、move、drag、scroll、context menu。
- `components::button(ui, id)`：薄 builder，内部组合 `Stack + Rect + Row + Text`。
- `components::checkbox(ui, id)`：无状态 checkbox，点击回调 next checked。
- `components::radio(ui, id)`：无状态 radio，点击回调 next selected。
- `components::toggleSwitch(ui, id)`：无状态 switch，点击回调 next checked。
- `components::progress(ui, id)`：进度条，value 范围 `0.0f - 1.0f`。
- `components::slider(ui, id)`：滑块，通过 `range/step` 设置业务范围和离散刻度，点击、拖动或键盘回调 next value。
- `components::input(ui, id)`：基础文本输入，页面传 value，组件回调 next value。
- `components::segmented(ui, id)`：分段选择，点击回调 next index。
- `components::tabs(ui, id)`：标签页切换，点击回调 next index。
- `components::navbar(ui, id)` 按 `NavbarItem::value` 选择导航项，支持紧凑模式、品牌区和底部内容。
- `components::scroll(ui, id)`：滚动条，绑定 Runtime scroll state 后由 Runtime 更新 thumb transform。
- `components::scrollView(ui, id)` 自动测量可完整构建的滚动内容。普通滚动由 Runtime 更新变换，按偏移调整内容的页面可以显式请求重组。
- `components::virtualList(ui, id)`：固定行高虚拟列表，适合超长纵向列表；组件按 `offset + viewport + overscan` 只 compose 可见 slot，行回调收到真实 index、宽度和行高。回调 id 是可见 slot id，不是业务行 id；需要保存行级业务状态时，用真实 index 或业务 key 存在页面状态里。
- `components::virtualMasonry(ui, id)` 按列宽计算卡片高度，布局时将新卡片排入当前最短列，构建视口及预取区内的卡片。
- `components::dropdown(ui, id)`：下拉选择，页面传 selected，组件回调 next index；开关状态可内部保存并以 `defaultOpen` 初始化，也可用 `bindOpen` 或 `open + onOpenChange` 受控。
- `components::datePicker(ui, id)`：dialog 式日期选择器，页面传 date/open，面板内调整是 draft，点击 `Done` 后才回调 next date。
- `components::timePicker(ui, id)`：dialog 式时间选择器，页面传 time/open，面板内调整是 draft，点击 `Done` 后才回调 next time。
- `components::colorPicker(ui, id)`：dialog 式颜色选择器，页面传 color/open，RGB slider 和色块只改 draft，点击 `Done` 后才回调 next color。
- `components::dataTable(ui, id)`：固定行高虚拟表格，支持类型化数据、排序筛选、列宽调整及按业务 key 单选/多选。
- `components::form(ui, id)`：统一标签列、控件行与操作区布局；`components::label(ui, id)` 提供默认垂直居中的文本。
- `components::menuBar(ui, id)`：客户区菜单栏，支持级联菜单、禁用项、分隔线和键盘导航。
- `components::dialog(ui, id)`：模态对话框，页面传 open 状态。
- `components::toast(ui, id)`：toast 提示，支持 duration。
- `components::tooltip(ui, id)`：轻量提示浮层，支持 anchor、title/value、hover source 和圆润 Polygon 指针，指针边缘走 polygon shader 抗锯齿。
- `components::contextMenu(ui, id)`：右键菜单，支持 position、screen、递归 `ContextMenuItem`、open / onOpenChange；多级菜单通过 `onSelectPath` 返回索引路径。
- `components::lineChart(ui, id)`：折线图，通过 `.style(components::LineStyle::...)` 支持 Linear / Curve / Step 线型，折线段使用 capsule polygon 绘制，hover 数据点显示 tooltip。
- `components::barChart(ui, id)`：柱状图，hover 柱子显示 tooltip。
- `components::pieChart(ui, id)`：饼图，用 `Polygon` 绘制扇区，hover 扇区显示 tooltip。
- `components::workshop::cardSlider(ui, id)` 用于图文卡片轮播，支持自动切换、倾斜效果和索引回调。

下面的按钮把计数保存在当前页面作用域。点击后 `Signal` 通知读取它的组合更新。

```cpp
auto* count = &ui.state<eui::Signal<int>>("clicks");
components::button(ui, "counter")
    .size(180.0f, 54.0f)
    .text("Clicks " + std::to_string(count->get()))
    .onClick([count] { count->set(count->peek() + 1); });
```

## Runtime 行为

内部 Runtime 负责：

- 持有 `Ui`。
- 计算整页或受影响顶层容器的逻辑坐标。
- 按 ID 缓存 Rect / Polygon / Text / Image / Svg / Shadertoy 实例，Image 与 Svg 共用图片渲染路径。
- 树结构等发生变化后，清理失效的图元、交互状态和脏区记录。`ui.state` 的生命周期由[状态作用域](state.md#状态的作用域与生命周期)管理。
- 统一处理 pointer event、hit-test、press capture、click。
- disabled 父节点会禁用整棵子树的交互、焦点、文本输入和 IME 光标状态。
- 维护滚动状态。滚轮输入累加速度并按时间衰减，滚动条拖动直接更新偏移。普通滚动只需更新变换和脏区。开启 `.composeOnScrollOffsetChange()` 或写入已订阅的偏移 `Signal` 时也会触发重组。
- interactive blocker 会阻断下层 hover / click / focus；弹层、侧边栏、遮罩和面板背景应声明透明或实体 hit rect 来吃掉事件。
- 维护 hover / press 动画状态。
- 推进 transition 动画。
- 维护 dirty rect。
- 使用离屏 framebuffer cache + scissor 做 Runtime 层脏区重绘；后端再负责 cache blit 和窗口 present。
- 在 `layout()` 后缓存同级绘制顺序和子树能力标记，避免 update / hit-test / render 热路径反复分配、排序和扫描无关子树。
- 自动 retained layer cache 会缓存稳定静态子树；候选判断使用 layout/update 阶段缓存的子树标记，避免动画帧里重复递归扫描。
- 对静态、无交互、无动画、无 timer、无 scroll、无 dirty key 的子树做保守 early-out；指针不在子树 bounds 内且没有继承 transform / opacity 变化时，可以复用上一帧 paint bounds。
- 指针没有移动、没有按键边沿、树结构没有变化且上一帧没有动画时，Runtime 会复用上一帧 hover 命中目标，避免复杂静态页面每帧重新全树 hit-test。
- 处理 DPI scale。
- render / shutdown。

单纯的 hover、按压和过渡动画可以直接更新视觉属性。点击回调改变页面状态后，Runtime 按依赖和更新请求决定重组哪些顶层区域，必要时重新执行 `app::compose`。绘制范围单独判定，树结构或窗口尺寸变化会触发整屏重绘。详见[刷新分层](events.md#刷新分层)。

## 当前限制

- 已有基础 z-index、矩形 clip 和 Runtime scroll state；复杂圆角 clip、嵌套滚动区域的事件冒泡还没做。
- 普通页面使用 `components::scrollView`。固定行高长列表使用 `components::virtualList`，多列不等高卡片使用 `components::virtualMasonry`。底层 `components::scroll` 只负责滚动条，需要和内容容器绑定同一个滚动状态。
- 已有独立键盘 Press/Repeat/Release、应用级快捷键、focus / text input / 选择 / 剪贴板 / 撤销 / 重做 / IME 预编辑组合串和系统候选窗口定位。
- 还没有事件冒泡。
- 已有左/中/右/X1/X2 button 事件、click / press / release / pointer move / hover / context menu / key / text input / scroll / 多按钮 drag 回调；局部坐标或组合手势开发使用 `components::mouseArea`，简单点击直接绑定可视图元。
- 默认 hit-test 按布局矩形计算；开启 `.transformedHitTest()` 后会按元素当前 transform 和父容器继承矩阵反投影命中。
- 脏区渲染是保守矩形，复杂重叠场景可能扩大重绘区域。Runtime 可以只重绘脏区，Vulkan 可以按 dirty rect 同步 render cache；最终 present 是否也是脏区提交取决于平台窗口系统、图形 API 和驱动能力。
- 当前优化是 Runtime 级遍历、framebuffer cache、dirty rect 和自动 retained layer cache 的组合；OpenGL/Vulkan 后端都提供 retained layer 资源。它不是完整 retained scene graph，复杂 blur、动态 image/svg、交互和动画子树仍会走普通 dirty repaint。
