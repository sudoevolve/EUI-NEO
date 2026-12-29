# 布局系统

布局系统位于 `core/layout.h`，是 header-only 的纯计算模块，不依赖 OpenGL。DSL 中的 `Row / Column / Stack / Flow` 最终都会转换成 `core::Node` 进行 measure 和 layout。

## 布局调试器

布局检查器在 Debug 和 Release 构建中都默认关闭，F12 按普通按键分发。要在主窗口使用检查器，请在 `app::dslAppConfig()` 中显式设置 `.layoutInspector(true)`。Gallery 已在自己的配置里开启。

```cpp
#include "eui_neo.h"

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.layoutInspector(true);
    return config;
}

void compose(eui::Ui& ui, const eui::Screen&) {
    ui.row("tools").size(320, 80).padding(12).content([&] {
        components::button(ui, "inspect").text("检查布局")
            .onClick([&ui] { ui.openLayoutInspector(); });
    });
}

} // namespace app
```

子窗口需要在自己的 `app::DslWindowConfig` 中显式设置 `.layoutInspector(true)`。仅用 F12 查看布局时可以省略示例按钮。若需提供 Gallery 的源码复制功能，请在每次整页组合时调用 `ui.enableLayoutInspector(sourceFor, starterFor)` 注册源码回调。该调用只提供源码，窗口配置未开启检查器时，`ui.openLayoutInspector()` 也不会生效。

1. 按 **F12** 或点击示例按钮。移动鼠标预览命中区域，单击锁定组件。检查期间会拦截页面点击和键盘输入，避免误触。鼠标放在滚动视口上时仍可用滚轮浏览。
2. 青色框显示位置和尺寸，橙色框显示外边距范围，蓝紫色框显示扣除内边距后的区域。面板坐标与宽高使用逻辑单位，Margin 和 Padding 按左、上、右、下排列。旋转后的轮廓显示轴对齐包围框。
3. **Parent** 和 **Child** 沿命中路径切换层级。**Copy ID** 复制含页面和作用域前缀的完整 ID。用 **Pick** 重新拾取，按 **Esc** 或 **F12** 关闭。

滚动视口、卡片和列表里的自定义内容可以单独选取。例如在 Gallery 的 Style 页点击 **Heading 36**，会选中 `gallery.pages.style.txt.h1`。按钮等控件的内部文字默认选中整个控件，需要查看内部节点时可点击 **Child**。多行文字若共用一个 `ui.text` 节点，选区覆盖这个节点的全部行。

自定义容器构建器可在布局的 `.content(...)` 中用 `ui.componentContent(callback, ui)` 调用接收 `Ui&` 的用户回调。检查器会保留这些子节点的独立选区。

## 容器类型

```cpp
enum class LayoutType {
    Row,
    Column,
    Stack,
    Flow
};
```

- `Row`：子元素横向排列。
- `Column`：子元素纵向排列。
- `Stack`：子元素叠放。
- `Flow`：子元素横向流式排列，放不下时自动换行。

DSL 写法：

```cpp
ui.row("toolbar")
ui.column("content")
ui.stack("root")
ui.flow("chip.group")
```

## 对齐

```cpp
enum class Align {
    START,
    CENTER,
    END
};
```

每个布局节点有：

- `mainAlign`：主轴对齐。
- `crossAlign`：交叉轴对齐。

规则：

- `Row` 主轴是 x，`crossAlign` 控制 y。
- `Column` 主轴是 y，`crossAlign` 控制 x。
- `Stack` 使用 `mainAlign` 控制 y，使用 `crossAlign` 控制 x。

DSL 写法：

```cpp
.justifyContent(eui::Align::CENTER)
.alignItems(eui::Align::CENTER)
.align(eui::Align::CENTER, eui::Align::CENTER)
```

## 尺寸模式

```cpp
enum class SizeMode {
    Fixed,
    WrapContent,
    Fill
};
```

`SizeValue`：

```cpp
SizeValue::fixed(240.0f)
SizeValue::wrapContent()
SizeValue::fill()
```

DSL 写法：

```cpp
.width(240.0f)
.height(70.0f)
.size(240.0f, 70.0f)
.width(eui::SizeValue::fill())
.height(eui::SizeValue::wrapContent())
.fill()
.wrapContent()
```

尺寸约束不会自动裁剪绘制内容。文本用 `.overflow(eui::overflow::Clip)` 裁剪、`Ellipsis` 显示省略号，或 `.wrap()` 换行；`.maxLines(n)` 限制行数。换行文本会按分配的宽度重算高度，后续兄弟节点按新高度排列；Stack 的 fill 宽度文本也会更新父容器的包裹高度。示例见 [Text DSL](dsl.md#text-dsl)。

当前 `Fill` 已支持基础的剩余空间分配，并可结合显式 `flexGrow / flexShrink` 使用。Row / Column 在主轴分配空间时会先用自身 fixed / fill 结果约束 inner size，再把分配后的尺寸作为约束重新测量子项，因此 fixed、wrapContent 和 fill 子项都可以参与 grow / shrink，且不会按外层更大的 available size 越过父容器。Stack 会在自身最终尺寸确定后，把 fill 子项按自身 inner size 重新测量，适合用 `.fill()` 写普通叠放背景层。默认 `flexShrink` 为 0，避免固定尺寸控件在空间不足时被意外压扁。它仍是轻量实现，不等同于完整 CSS Flexbox。

## 位置

同级绘制顺序按子树最大 `zIndex` 稳定排序：容器内的高层级弹层会提升其祖先子树相对兄弟容器的绘制顺序，命中测试使用同一顺序。`.stackingContext()` 将内部层级限制在该节点内，外部仅按该节点自身 zIndex 排序；Dialog 默认启用。相同层级保留声明顺序。子树最大值在既有后序遍历中汇总，不增加额外遍历；该排序不会穿透祖先 `.clip()`，需要跨裁剪区的弹层应放在未裁剪的上层 overlay 容器中。

布局位置是逻辑坐标，原点在左上角，y 向下。

```cpp
.x(40.0f)
.y(24.0f)
.position(40.0f, 24.0f)
```

在 `Stack` 中，指定 x/y 会覆盖对应方向的自动对齐；未指定时按 `align` 规则放置。`Stack.wrapContent()` 会把子项正向 x/y 偏移计入包裹尺寸，例如 `.x(100).size(50, 40)` 会让 Stack 至少包到 150 宽。Stack 子项使用 `.fill()` 时，会填充 Stack 的最终 inner width / inner height，不会按外层传入的可用尺寸越过父 Stack。

在 `Row / Column / Flow` 中，子项位置由布局流决定，推荐把显式定位主要用于 `Stack`。

## IgnoreLayout

装饰背景、调试框和不应该占据布局流的覆盖层可以使用：

```cpp
.ignoreLayout()
```

元素仍会渲染、仍参与同级 zIndex / hit-test 规则，但不会参与父容器的 measure、gap、Row / Column / Flow 排列，也不会撑开 `wrapContent` 或 `scrollView` 内容高度。父容器会在自身尺寸确定后，按父内容区重新测量 ignoreLayout 子项；`.fill().ignoreLayout()` 会填满父内容区。

示例：

```cpp
ui.column("lane")
    .size(240.0f, 96.0f)
    .padding(12.0f)
    .justifyContent(eui::Align::CENTER)
    .alignItems(eui::Align::CENTER)
    .content([&] {
        ui.rect("lane.bg")
            .fill()
            .ignoreLayout()
            .color({0.12f, 0.14f, 0.18f, 1.0f})
            .build();

        ui.text("lane.text")
            .size(120.0f, 28.0f)
            .text("content")
            .build();
    });
```

不要用 `z(-1)` 代替 `.ignoreLayout()`。`zIndex` 只表达绘制层级，不表达是否参与布局。

## Margin 与 Gap

Margin：

```cpp
.margin(8.0f)
.margin(12.0f, 8.0f)
.margin(12.0f, 8.0f, 12.0f, 8.0f)
```

Gap：

```cpp
.gap(12.0f)
```

`gap` 对 `Row`、`Column` 和 `Flow` 的子元素间距有意义。

`Flow` 同样使用 `gap` 控制同一行内间距，并用 `lineGap` 控制换行后的行距：

```cpp
.gap(12.0f)
.lineGap(10.0f)
```

## Padding

容器现在支持内边距，会参与 measure 和 layout。

```cpp
.padding(12.0f)
.padding(16.0f, 12.0f)
.padding(20.0f, 14.0f, 20.0f, 14.0f)
```

优先用 `padding` 表达容器内部留白，而不是额外套一层仅用于缩进的空容器。

## Min / Max 尺寸

布局节点现在支持最小/最大尺寸约束：

```cpp
.minWidth(180.0f)
.minHeight(44.0f)
.minSize(180.0f, 44.0f)

.maxWidth(420.0f)
.maxHeight(280.0f)
.maxSize(420.0f, 280.0f)
```

这在响应式卡片、按钮组和表单区域里比手动 `std::min/std::max` 计算更稳定。

## Flex

`Row` / `Column` 主轴上支持基础 flex 分配：

```cpp
.width(eui::SizeValue::fill())
.flexGrow(1.0f)
.flexShrink(1.0f)

.flex(1.0f, 1.0f)
```

规则：

- 主轴上 `Fill` 或显式 `flexGrow > 0` 的子项会参与剩余空间分配。
- 显式设置 `flexShrink > 0` 的子项在空间不足时会参与压缩；默认不压缩。
- Row / Column 会先用自己的 fixed / fill 尺寸约束 flex 计算；即使外层测量传入更大的 available size，子项也不会按外层宽高溢出父容器。
- 分配后的主轴尺寸会强制回写到子项 measure，fixed 子项也能被 grow / shrink；交叉轴仍按自身尺寸、fill 或外部约束计算。
- 这是轻量分配模型，适合常见等比分栏、自适应表单和控制组，不包含完整 CSS flex 的 basis / wrap / order 等语义。

## Measure / Layout 流程

Runtime 在整页组合后为所有顶层容器计算布局。若一个顶层 `Row`、`Column`、`Stack` 或 `Flow` 用 `.reactiveContent(...)` 声明子树，更新时可以只重建该容器的子节点，保留容器自身的尺寸、位置和样式。窗口尺寸或焦点变化时，布局范围可能扩大到整页。

`.reactiveContent(...)` 只接受顶层布局和非空回调，嵌套使用会抛出 `std::invalid_argument`。普通子布局使用 `.content(...)`。依赖收集和捕获规则见[状态模型](state.md)。

每棵需要更新的树都会经过以下步骤。

1. 把 DSL `Element` 树转换为 `core::Node` 树。
2. 调用 `measure(availableWidth, availableHeight)` 计算尺寸。
3. 调用 `layout(x, y)` 计算最终 frame。
4. 把每个 `Node::frame()` 写回对应 `Element::frame`。

最终 frame 存在逻辑坐标中，渲染阶段再乘 `dpiScale` 转成 framebuffer 像素。

## Row 示例

```cpp
ui.row("toolbar")
    .size(420.0f, 64.0f)
    .gap(12.0f)
    .alignItems(eui::Align::CENTER)
    .content([&] {
        components::button(ui, "save")
            .size(120.0f, 44.0f)
            .text("Save")
            .build();

        components::button(ui, "cancel")
            .size(120.0f, 44.0f)
            .text("Cancel")
            .build();
    });
```

Row 会：

1. 计算所有子元素 outer width 总和。
2. 加上 gap。
3. 根据 `justifyContent` 决定 x 起点。
4. 根据 `alignItems` 决定每个子元素 y。

## Column 示例

```cpp
ui.column("panel.content")
    .size(360.0f, 260.0f)
    .gap(10.0f)
    .justifyContent(eui::Align::CENTER)
    .alignItems(eui::Align::CENTER)
    .content([&] {
        ui.text("title")
            .size(300.0f, 42.0f)
            .text("Gallery")
            .fontSize(32.0f)
            .build();

        components::button(ui, "primary")
            .size(220.0f, 58.0f)
            .text("Open")
            .build();
    });
```

Column 会：

1. 计算所有子元素 outer height 总和。
2. 加上 gap。
3. 根据 `justifyContent` 决定 y 起点。
4. 根据 `alignItems` 决定每个子元素 x。

## Stack 示例

```cpp
ui.stack("stage")
    .size(600.0f, 320.0f)
    .content([&] {
        ui.rect("stage.bg")
            .size(600.0f, 320.0f)
            .color({0.10f, 0.12f, 0.16f, 1.0f})
            .build();

        ui.rect("actor")
            .x(active ? 420.0f : 40.0f)
            .y(80.0f)
            .size(120.0f, 80.0f)
            .transition(0.3f)
            .build();
    });
```

Stack 会按声明顺序绘制，后声明的元素盖在前面的元素上。Stack 使用 wrapContent 时，显式 x/y 的正向偏移会参与父级尺寸计算，适合做徽标、叠层和小型舞台区域；负向偏移仍视为向外溢出。

## Flow 示例

```cpp
ui.flow("toolbar.actions")
    .width(520.0f)
    .height(eui::SizeValue::wrapContent())
    .gap(12.0f)
    .lineGap(10.0f)
    .content([&] {
        components::button(ui, "save")
            .size(140.0f, 44.0f)
            .text("Save")
            .build();

        components::button(ui, "export")
            .size(160.0f, 44.0f)
            .text("Export CSV")
            .build();

        components::button(ui, "share")
            .size(132.0f, 44.0f)
            .text("Share")
            .build();
    })
    .build();
```

`Flow` 适合按钮组、标签组、属性卡片、筛选项等“横向优先，但需要自动换行”的内容。

## 与脏区渲染的关系

布局系统只计算逻辑 frame。Runtime 会用 frame 和视觉属性计算 dirty rect：

- frame 变化会标记旧区域和新区域的 union。
- shadow / blur 会扩大脏区。
- text frame / color / opacity / transform 变化会标记文本区域。
- 容器 transform 会继承到子树渲染，脏区按投影矩阵变换后的外接矩形保守计算。

因此写 DSL 页面时不需要手动标记脏区。

## 当前限制

- `Flow` 从左到右排列并自动换行。多列不等高卡片由 [virtualMasonry](components.md#virtualmasonry) 按列累计高度排布。
- `flexGrow / flexShrink` 已可用，fixed 子项也会按主轴分配结果重新测量，但仍不包含完整 CSS flexbox 的 basis / wrap / order 等语义。
- `clip` 仍是基础矩形裁剪；更完整的滚动容器建议优先用 `components::scrollView`。
- `z-index` 只影响同级绘制和 topmost hit-test，不参与布局。
- `.ignoreLayout()` 适合装饰层和调试覆盖层；业务内容仍应留在正常布局流里，避免读屏、命中和滚动高度语义混乱。
- transform 后的视觉位置不会反向改变布局占位；默认命中矩形仍来自布局 frame，开启 `.transformedHitTest()` 后才会用当前投影矩阵反算命中。容器 transform 是渲染阶段能力，不参与 measure / layout。2.5D 透视只改变渲染投影，不引入真实 depth layout。
