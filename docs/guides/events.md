# 事件系统

控件默认的 Tab 导航、Enter/Space 激活、组方向键切换与弹层焦点恢复见[键盘与控件语义](keyboard-accessibility.md)。自定义控件继续使用本文的 `onKeyEvent`、`onTextInput` 和指针回调。

事件类型位于 `core/input/input_types.h`，窗口相关输入队列和后端回调位于 `core/input/input_state.h`。内部 Runtime 在每次 update 时统一驱动输入状态，页面和组件不直接读 GLFW/SDL2 鼠标状态，也不自己维护 hover / pressed。

Linux X11 + GLFW 下，XIM 消费的按键不会作为普通 key press/release 派发给控件，也不会更新按键去重时间戳；输入法异步转发的未过滤事件仍会正常派发。这避免组合态 Backspace/Enter/方向键同时修改已提交文本。修复只作用于 bundled/fetched GLFW 的 X11 后端，自定义外部 GLFW target 不修改。IBus Backspace 已人工验证；Fcitx、候选导航、修饰键和重复键仍需 Linux 环境补充验收。

## PointerEvent

```cpp
struct PointerEvent {
    double x;
    double y;
    double deltaX;
    double deltaY;
    PointerAction action;
    PointerButton button;
    PointerButtons buttons;
    KeyModifiers modifiers;
    bool touch;
};
```

- `x / y`：当前指针坐标，已按 `pointerScale` 转换到 framebuffer 命中测试坐标。
- `deltaX / deltaY`：与上一条已派发 pointer 事件位置的差值。
- `action`：`Move`、`Press`、`Release` 或失焦产生的 `Cancel`。
- `button`：当前边沿事件对应的 `Left/Middle/Right/X1/X2`；移动事件为 `None`。
- `buttons`：事件发生后的完整按下集合，可用 `event.isDown(button)` 查询。
- `modifiers`：事件发生时的 Control、Shift、Alt、Super、CapsLock 和 NumLock 快照。
- `touch`：事件是否被识别为触摸输入；普通鼠标事件为 `false`，SDL2 和 Windows/Linux GLFW 的原始触摸 pointer 为 `true`。

当前封装了鼠标多按钮 pointer、SDL2 单指触摸 pointer、右键上下文菜单、独立键盘按键、文本输入、IME 预编辑组合串、滚轮和多按钮拖拽事件。IME 光标矩形和 Windows 组合窗口字号会同步到输入框。

SDL2 第一根手指仍按左键 pointer 处理，单指移动继续产生像素滚动；第二根手指加入时会取消单指按压，避免手势结束时误触发 click。两指及以上会通过 `GestureEvent` 提供中心点平移、缩放比例和旋转角度；手势结束或窗口失焦时会发送 `End` 或 `Cancel`。多指手势阶段不再产生单指滚动。

Windows/Linux GLFW 的原始触屏输入遵循同一状态机。缩放使用全部触点相对中心的分布，旋转使用相邻输入之间全部触点的对应方向计算，顺时针为正。增减触点会重建计算基线，避免跳变；手指数降到一根时结束手势，剩余手指全部抬起前不会重新触发点击或单指滚动。重合触点和非有限坐标不会产生无效缩放或旋转值。

## GestureEvent

```cpp
struct GestureEvent {
    GesturePhase phase; // Begin, Update, End, Cancel
    double x;
    double y;
    double deltaX;
    double deltaY;
    double scale;
    double rotation;
    unsigned int touchCount;
};
```

- `x / y`：手势中心点，使用 framebuffer 命中测试坐标。
- `deltaX / deltaY`：手势中心点本次移动距离。
- `scale`：本次增量缩放因子；大于 1 表示放大，小于 1 表示缩小。
- `rotation`：本次增量旋转角度，单位为度。SDL2 触摸屏按屏幕坐标计算，顺时针为正；原生系统手势的方向取决于系统报告。
- `touchCount`：当前参与手势的触点数；原生系统未提供时为 `0`。

通用 builder 可通过 `.onGesture(callback)` 订阅手势。回调在手势开始时命中一个元素，后续更新和结束事件会捕获到同一元素。

上层 `.blockPointer()` 等交互遮罩会阻挡手势命中，避免缩放、旋转穿透弹层；禁用的遮罩不参与命中。

SDL2 使用带有效窗口 ID 的直接触摸事件计算平移、缩放和旋转；Linux 的 SDL2 X11/Wayland 后端可提供触摸屏事件，取决于 SDL2 构建和系统设备。macOS SDL2 的触控板原始触点没有窗口 ID，不能作为窗口内触摸屏坐标，因此不会作为此手势派发；触控板滚动仍走 `onScroll`。

GLFW 在 Windows 上注册 `WM_TOUCH` 原始触点并过滤系统重复鼠标事件，同时保留 `WM_GESTURE` 系统手势入口；Windows 精确式触控板是否提供缩放、旋转取决于系统和驱动，不能保证通过 `WM_GESTURE` 获取。在 macOS 上接入原生触控板缩放与旋转。Linux GLFW 使用 XInput 2.2 触摸事件、XInput 2.4 触控板手势，以及 Wayland 的 `wl_touch` 和 `pointer-gestures-unstable-v1` 触控板缩放、旋转与多指滑动；触控板普通滚动仍通过 `onScroll` 派发。X11 手势取决于 XInput 版本和输入驱动，Wayland 触控板手势取决于合成器是否提供该协议；设备或系统没有提供数据时不会伪造手势。

Linux 构建 GLFW 原生触控需要相应的 XInput2 和 Wayland 开发文件及 `wayland-protocols`。使用外部 GLFW 时，只有能够检测到的原生后端会启用；Wayland 支持需要 GLFW 3.4，自定义源码 target 应提供 `GLFW_BUILD_X11` / `GLFW_BUILD_WAYLAND` 配置。自动测试覆盖触摸状态机、Wayland 回调转换及 X11/Wayland 初始化，但不能替代触摸屏和触控板实机验证。

## FileDropEvent

控件通过 `.onFileDrop([](const eui::FileDropEvent& event, const eui::Rect& bounds) { ... })`
接收外部文件或目录。`event.paths` 保存 UTF-8 路径；`event.x/y` 和 `bounds` 使用 framebuffer 像素单位。
命中最上层 interactive 节点后停止分发，`.blockPointer()` 遮罩会阻挡下层接收。

GLFW 使用拖入回调中的光标位置。SDL2 不提供原始落点；Windows、X11 和 Cocoa 使用收到批次时的
实时全局光标坐标，换算到接收窗口，可能与原始落点略有时间差。SDL2 Wayland 等无法可靠查询全局
位置的平台会设置 `event.hasPosition=false`，坐标置零，不猜测控件目标。

主窗口和子窗口配置均支持窗口级 `.onFileDrop`，在坐标未知或没有命中 interactive 节点时接收文件；
已被控件或遮罩消费的事件不会再次分发。回调无需坐标也能处理 `event.paths`：

```cpp
app::DslAppConfig{}.onFileDrop([](const eui::FileDropEvent& event) {
    // 导入 event.paths；仅在 event.hasPosition 为 true 时使用 event.x/y。
});
```

窗口输入被模态子窗口禁用或失焦取消时，待处理的文件拖入也会清空。

## InteractionState

```cpp
struct InteractionState {
    bool hover;
    bool pressed;
    bool clicked;
    bool pressStarted;
    bool released;
    bool canceled;
    bool drag;
    bool active;
    bool changed;
    PointerButton activeButton;
    double dragStartX;
    double dragStartY;
    double dragDeltaX;
    double dragDeltaY;
};
```

- `hover`：当前指针命中该元素，并且它是最上层命中的 interactive 元素。
- `pressed`：该元素处于按下捕获状态，且拥有捕获的按钮仍按住。
- `clicked`：在该元素上按下，释放时仍回到该元素范围内。
- `pressStarted`：本帧在该元素上开始按下。
- `released`：本帧释放了该元素的按下捕获。
- `canceled`：本帧因失焦、隐藏或禁用取消了捕获。
- `active`：该元素捕获了当前按下序列。
- `activeButton`：开始本次捕获的按钮，只有该按钮的 release/cancel 能结束捕获。
- `drag`：按下后移动超过元素配置的 `dragThreshold`。
- `changed`：交互状态在本帧发生变化。

按下捕获是底层交互系统的一部分：在某个元素上按下后，拖动期间不会让其它元素抢走这次按下序列。拖出再释放不会触发 click，拖出后再拖回元素内释放会触发 click。

## DSL 写法

通用 builder 现在支持交互：

```cpp
ui.text("link")
    .size(240.0f, 32.0f)
    .text("Open project")
    .interactive()
    .onClick([] {
        eui::platform::openUrl("https://github.com/sudoevolve/EUI-NEO");
    })
    .build();
```

`Row / Column / Stack / Flow / Rect / Polygon / Text / Image / Svg` 都可以通过 `.interactive()` 和 `.onClick(...)` 进入命中测试。`.onClick(...)` 会自动开启 interactive，并把 cursor 设置为手型。

通用交互方法：

```cpp
.interactive(true)
.blockPointer()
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
.onGesture(callback)
.onFileDrop(callback)
.onDrag(callback)
```

`onPress` 在指针按下时触发，适合需要立即响应的按压操作；`onRelease` 在一次有效按压结束、指针松开或被取消时触发，可通过 `event.action` 区分 `Release` 与 `Cancel`。`onClick` 使用标准按钮语义，只有指针在元素内按下并在元素内松开才触发。默认只接受左键；需要中键、右键或侧键时，使用 `.acceptedButtons(...)` 显式声明。

底层 DSL 回调直接暴露 Runtime 的原始事件和布局 bounds。默认命中按布局矩形判断；开启 `.transformedHitTest()` 后，Runtime 会把屏幕坐标通过当前 transform 和父容器继承矩阵反投影回元素坐标，再判断是否命中。`HitTestMode::None` 只跳过元素自身命中，不会禁用子树。

Runtime 命中测试按绘制顺序从最上层往下找，命中第一个符合条件的元素后停止。因此同一位置不会同时触发多层 interactive 元素的 hover / click。focus 命中也会被上层 interactive 元素阻断：如果最上层命中的是 sidebar scrim、modal panel 背景、透明 hit rect 这类非 focusable interactive blocker，Runtime 会清空焦点并停止继续查找，后面的 input 不会被点击穿透。

`.disabled(true)` 会禁用当前元素及其整棵子树。禁用子树不会参与 hover / click / scroll / focus 命中；如果旧焦点或旧按下捕获落在禁用子树里，Runtime 会在更新时让它失效，隐藏 dialog、popover、drawer 时不需要给每个子控件单独写禁用判断。

普通按钮、菜单项和简单 hover 视觉应由自身可视图元直接绑定 DSL 回调。需要局部逻辑坐标、拖拽阈值、滚轮步进、右键或 click-after-drag 抑制时，再使用组件层的 `components::mouseArea(...)`；它会把坐标转换成局部逻辑坐标，并封装 tap、press、release、hover、move、drag、scroll、context menu。

```cpp
components::mouseArea(ui, "stage.input")
    .size(width, height)
    .acceptedButtons(eui::PointerButton::Left |
                     eui::PointerButton::Middle |
                     eui::PointerButton::Right)
    .scrollStep(0.18f)
    .dragThreshold(3.0f)
    .onTap([](const components::MouseEvent& event) {
        if (event.modifiers.shift) {
            // Shift + click 范围选择
        }
    })
    .onMove([](const components::MouseEvent& event) {
        // hover 时持续返回当前热区内逻辑坐标
    })
    .onDrag([](const components::MouseDragEvent& event) {
        if (event.button == eui::PointerButton::Middle) {
            // 中键拖动画布
        }
    })
    .onScroll([](const components::MouseScrollEvent& event) {
        // event.stepY 是按 scrollStep 和 maxScrollStep 处理后的步进
    })
    .build();
```

`MouseEvent`/`PointerEvent` 的 `button` 表示本次 press/release 的按钮，`buttons` 表示事件发生后仍按住的完整按钮集合，`modifiers` 是同一时刻的修饰键快照。拖拽由最初按下的 `button` 捕获，其他按钮的松开不会终止它。右键短按仍触发 `onContextMenu`；右键拖动超过阈值后不会再触发 context menu。

键盘按键与文本输入是两条独立通道。焦点元素通过 `onKeyEvent` 接收完整的 `Press/Repeat/Release`，并返回是否消费；未消费的事件继续交给 `DslAppConfig::onKeyEvent` 或当前 `DslWindowConfig::onKeyEvent`。文字、粘贴和 IME 预编辑只进入 `onTextInput`。

```cpp
.focusable()
.onKeyEvent([](const eui::KeyEvent& event) -> bool {
    if (event.key == eui::InputKey::LeftShift) {
        return true;
    }
    return false;
})
```

## 热区选型与命名规范

Runtime 统一负责命中测试、clip、disabled、transform、按下捕获和 click/release 派发；组件不要自行读取原生鼠标，也不要保存 `InteractionState`。

| 场景 | 推荐写法 |
| --- | --- |
| 按钮、菜单项等可视控件本身就是热区 | 在可视图元上直接使用 `.onClick(...)`、`.onPress(...)` 等 DSL 回调 |
| 透明或独立热区，或需要局部坐标、拖拽、滚轮、右键 | `components::mouseArea(ui, id)` |
| 弹窗、下拉菜单、侧栏面板等只需阻止事件穿透 | `.blockPointer()` |

`.blockPointer()` 只表示参与命中并阻止底层 pointer，不表示业务动作，光标保持 Arrow。需要连滚轮也拦截时，再附加 `.onScroll([](const core::ScrollEvent&) {})`。不要使用 `.onClick([] {})` 作为透明阻挡层。

热区 ID 使用语义后缀：独立输入区用 `.input`，透明阻挡层用 `.hit` 或 `.block`，遮罩用 `.backdrop` 或 `.dismiss`。可视控件自身就是热区时，沿用该控件 ID，不额外复制一层透明热区。

## Rect 状态

只有 `Rect` 目前内置 hover / pressed 视觉状态：

```cpp
ui.rect("button.bg")
    .size(240.0f, 70.0f)
    .states(normal, hover, pressed)
    .transition(0.16f, eui::Ease::OutCubic)
    .onClick(callback)
    .build();
```

`.states(normal, hover, pressed)` 会设置：

- normal color
- hover color
- pressed color
- `interactive = true`
- 手型 cursor

Runtime 使用 `SmoothedValue<float>` 维护 hover / press blend，再混合颜色：

```text
normal -> hover -> pressed
```

## 组件中的事件

组件不要自己读鼠标，也不要保存 `InteractionState`。点击和简单 hover 视觉可以直接交给 Runtime；涉及拖拽、滚轮、局部坐标或 click-after-drag 抑制时，优先封装一层 `components::mouseArea(...)`。

```cpp
ui.stack(id)
    .size(w, h)
    .visualStateFrom(id + ".bg", 0.965f)
    .content([&] {
        ui.rect(id + ".bg")
            .size(w, h)
            .states(normal, hover, pressed)
            .onClick(onClick_)
            .build();

        ui.text(id + ".label")
            .size(w, h)
            .text(text_)
            .build();
    })
    .build();
```

`components::button(ui, id)` 就是这种写法：内部背景 rect 负责状态和点击，外层 stack 用 `visualStateFrom` 跟随按压缩放。

## Runtime 流程

每次 update 大致流程：

1. `consumePointerEvents(window, pointerScale)` 按原始顺序消费当前窗口的 move/press/release/cancel；连续 move 可以合并，按钮边沿不会合并。
2. `consumeKeyEvents()`、`consumeTextInput()` 和 `consumeScrollInput()` 分别消费当前窗口的独立队列。
3. 每个 pointer press 按 topmost focus hit-test 更新 focused element；上层 interactive blocker 会阻断焦点穿透。
4. 逐个 pointer 事件查找最上层 interactive 元素；已有 active 捕获时优先派发给捕获元素。
5. 更新 `InteractionState`，记录唯一 `activeButton`，只有匹配按钮的 release/cancel 能结束捕获。
6. 派发 pointer/scroll、焦点 `onKeyEvent`、应用级 `onKeyEvent` 以及独立的 `onTextInput`。
7. 根据 hover 设置窗口后端手型 cursor。
8. Rect 根据交互状态推进 hover / press 缓动并标记 dirty rect。

## 外部链接

跨平台打开 URL 使用 `eui/platform.h`：

```cpp
#include "eui_neo.h"

eui::platform::openUrl("https://github.com/sudoevolve/EUI-NEO");
```

当前实现：

- Windows：`ShellExecuteA`，CMake 链接 `shell32`。
- Linux：调用 `xdg-open`。
- macOS：调用 `open`。

`openUrl` 返回 `bool` 表示是否成功发起打开动作。它不等待浏览器或外部程序结束。

## 刷新分层

页面代码只需要关心 `app::requestUpdate()`：当自建后台线程、socket 或其他外部状态变化需要 UI 更新时，调用它请求下一帧重新 compose。

内部按层级区分：

- `core::platform::requestFrame()`：只唤醒事件循环并安排下一帧。
- `Runtime::composeRequested()`：Runtime 内部请求重新 compose。
- `Runtime::requestFullPaint()`：Runtime 内部请求整屏重画。
- dirty rect：普通 hover / press / transition / scroll 等视觉变化只标记局部脏区。

## 与脏区渲染

交互状态变化不会默认整页重绘：

- hover / press：只标记对应 rect 的 dirty rect。
- transition：标记旧视觉区域和新视觉区域的 union。
- click 修改 app 状态：Runtime 设置 `composeRequested()`，`include/eui/dsl_app.h` 重新 compose，并保守触发 full paint。

## 当前限制

- 已有独立按键 Press/Repeat/Release、原始修饰键、应用级快捷键、文本输入、focus manager、选择、剪贴板、撤销、重做、IME 预编辑组合串和系统 IME 候选窗口定位；自绘 IME 候选 UI 还没做。
- 没有事件冒泡和捕获阶段。
- SDL2 和 Windows/Linux GLFW 已支持原始触屏单指点击、拖动、像素滚动及多指平移、缩放、旋转；物理触摸屏和触控板仍需实机验收，系统未报告的原生触控板手势无法补算。
- 默认 hit-test 按布局矩形计算；开启 `.transformedHitTest()` 后会按元素当前 transform 和父容器继承矩阵反投影命中。
- 弹层、侧边栏、菜单等覆盖层需要显式声明 interactive blocker，例如透明 scrim 或 panel 背景 hit rect，用来阻断下层 hover / click / focus。
- Text / Image 可以接收 click，但没有内置 hover / pressed 视觉状态；需要视觉状态时通常叠一个 rect 或用组件封装。
