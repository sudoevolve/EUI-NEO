#pragma once

#include <core/render/shadertoy.h>

#include "core/layout.h"
#include "eui/signal.h"
#include "core/runtime/runtime_spatial_index.h"
#include "core/animation.h"
#include "core/accessibility.h"
#include "core/input/input_types.h"
#include "core/render/render_types.h"
#include "core/render/image_stream.h"
#include "core/render/gpu_image.h"
#include "core/render/text.h"
#include "core/render/text_types.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <functional>
#include <type_traits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::dsl {

namespace detail {

// Sharing only when copied keeps the common temporary builder allocation-free.
class ComponentBuild {
public:
    explicit ComponentBuild(const std::shared_ptr<int>& frame) : frame_(frame) {}
    ComponentBuild(const ComponentBuild& other) : frame_(other.frame_) {
        if (!other.shared_) other.shared_ = std::make_shared<bool>(other.done_);
        shared_ = other.shared_;
    }
    bool automatic() const {
        return !std::uncaught_exceptions() && !frame_.expired() &&
               (shared_ ? shared_.use_count() == 1 && !*shared_ : !done_);
    }
    bool start() { return !std::exchange(shared_ ? *shared_ : done_, true); }
private:
    std::weak_ptr<int> frame_;
    mutable std::shared_ptr<bool> shared_;
    bool done_ = false;
};

} // namespace detail

/** @copydoc core::AnimProperty */
using AnimProperty = core::AnimProperty;
/** @copydoc core::Ease */
using Ease = core::Ease;
/** @copydoc core::Transition */
using Transition = core::Transition;

/** @brief 把 Unicode codepoint 编码为 UTF-8 字符串。 */
inline std::string utf8(unsigned int codepoint) {
    std::string result;
    if (codepoint <= 0x7F) {
        result.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        result.push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        result.push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        result.push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
    return result;
}

/** @brief DSL 节点的布局或绘制种类。 */
enum class ElementKind {
    Row /**< 子节点横向排列。 */,
    Column /**< 子节点纵向排列。 */,
    Stack /**< 子节点叠放。 */,
    Flow /**< 子节点流式排列并换行。 */,
    Rect /**< 矩形图元。 */,
    Polygon /**< 多边形或折线图元。 */,
    Text /**< 文本图元。 */,
    Image /**< 图片来源。 */,
    Svg /**< SVG 图元。 */,
    Shadertoy /**< Shadertoy pass graph 图元。 */
};

/** @brief 指针按布局框、变换后区域命中或忽略本节点。 */
enum class HitTestMode {
    Layout /**< 使用未变换的布局矩形命中。 */,
    Transformed /**< 按视觉变换区域命中。 */,
    None /**< 该节点自身不参与命中。 */
};

/** @brief 隐藏时销毁或保留实例状态的策略。 */
enum class LoaderMode {
    DestroyOnHide /**< 隐藏时释放 loader 作用域状态。 */,
    KeepAlive /**< 隐藏时保留作用域状态。 */
};

/** @brief 当前可用 UI 区域逻辑宽高，已消除显示 DPI 与 UI 缩放影响。 */
struct Screen {
    /** @brief 逻辑宽度。 */
    float width = 0.0f;
    /** @brief 逻辑高度。 */
    float height = 0.0f;
};

/** @brief 指针捕获期间的局部增量与累计位移，使用逻辑单位。 */
struct DragEvent {
    /** @brief 横向坐标，单位遵循所属类型。 */
    double x = 0.0;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    double y = 0.0;
    /** @brief 本事件横向位移。 */
    double deltaX = 0.0;
    /** @brief 本事件纵向位移。 */
    double deltaY = 0.0;
    /** @brief 从本次拖动起点累计的横向逻辑位移。 */
    double totalX = 0.0;
    /** @brief 从本次拖动起点累计的纵向逻辑位移。 */
    double totalY = 0.0;
    /** @brief 引发事件或拥有捕获的鼠标按钮。 */
    PointerButton button = PointerButton::None;
    /** @brief 当前按下的按钮集合。 */
    PointerButtons buttons;
    /** @brief 事件发生时的键盘修饰状态。 */
    KeyModifiers modifiers;
};

/** @brief DSL 元素声明；保存布局、视觉、事件和子树，通常由 Ui 与 Builder 管理。 */
struct Element {
    // Internal bindings: unordered_map node addresses survive rehash. The
    // store changes its unique epoch before erasing nodes or clearing state.
    struct RuntimeBindings {
        std::uint64_t epoch = 0;
        std::array<void *, 4> entries{};
    };
    mutable RuntimeBindings runtimeBindings;
    // Non-owning. The owning tree rebuilds this link before dispatching input.
    const Element* parent = nullptr;
    mutable std::unique_ptr<runtime::SpatialIndex> childSpatialIndex;
    struct RetainedSignatureCache {
        std::uint64_t epoch = 0, geometry = 0, value = 0;
        float dpi = 0;
        bool valid = false;
    };
    mutable RetainedSignatureCache retainedSignatureCache;
    /** @brief 当前数据的类型标记。 */
    ElementKind kind = ElementKind::Stack;
    /** @brief 作用域内稳定的标识，不应随帧改变。 */
    std::string id;

    /** @brief 是否显式设置横向定位。 */
    bool hasX = false;
    /** @brief 是否显式设置纵向定位。 */
    bool hasY = false;
    /** @brief 相对父布局的逻辑横坐标。 */
    float x = 0.0f;
    /** @brief 相对父布局的逻辑纵坐标。 */
    float y = 0.0f;
    /** @brief 宽度尺寸模式与固定逻辑值。 */
    SizeValue width = SizeValue::wrapContent();
    /** @brief 高度尺寸模式与固定逻辑值。 */
    SizeValue height = SizeValue::wrapContent();
    /** @brief 参与父布局计算的四边逻辑外边距。 */
    EdgeInsets margin;
    /** @brief 左上右下的逻辑内边距。 */
    EdgeInsets padding;
    /** @brief Row/Column 相邻子项的逻辑间距。 */
    float spacing = 0.0f;
    /** @brief Flow 行间逻辑距离。 */
    float lineSpacing = 0.0f;
    /** @brief 主轴对齐方式。 */
    Align mainAlign = Align::START;
    /** @brief 交叉轴对齐方式。 */
    Align crossAlign = Align::START;
    /** @brief 最近一次布局的逻辑区域。 */
    LayoutRect frame;
    /** @brief 绘制和命中层级。 */
    int zIndex = 0;
    /** @brief 是否按布局框裁剪自身和子树。 */
    bool clip = false;
    /** @brief 布局最小宽度。 */
    float minLayoutWidth = 0.0f;
    /** @brief 布局最小高度。 */
    float minLayoutHeight = 0.0f;
    /** @brief 布局最大宽度；0 表示不限制。 */
    float maxLayoutWidth = 0.0f;
    /** @brief 布局最大高度；0 表示不限制。 */
    float maxLayoutHeight = 0.0f;
    /** @brief 主轴剩余空间扩张权重。 */
    float flexGrow = 0.0f;
    /** @brief 主轴空间不足时的收缩权重。 */
    float flexShrink = 0.0f;
    /** @brief 是否从父容器流式测量中排除。 */
    bool ignoreLayout = false;

    /** @brief RGBA 绘制颜色。 */
    Color color = {1.0f, 1.0f, 1.0f, 1.0f};
    /** @brief 线性渐变填充配置。 */
    Gradient gradient;
    /** @brief 边框样式或颜色。 */
    Border border;
    /** @brief 外阴影参数。 */
    Shadow shadow;
    /** @brief 不改变布局占位的视觉变换。 */
    Transform transform;
    /** @brief 圆角逻辑半径。 */
    float radius = 0.0f;
    /** @brief 阴影或背景模糊半径。 */
    float blur = 0.0f;
    /** @brief 不透明度，0 为透明、1 为不透明。 */
    float opacity = 1.0f;
    /** @brief 多边形或折线的局部点列。 */
    std::vector<Vec2> polygonPoints;
    /** @brief 折线逻辑描边宽度；0 使用填充。 */
    float strokeWidth = 0.0f;

    /** @brief UTF-8 显示文本。 */
    std::string text;
    /** @brief 字体族或字体文件；不可用时按字体栈回退。 */
    std::string fontFamily;
    /** @brief 逻辑字号，由渲染阶段应用 DPI 与 UI 缩放。 */
    float fontSize = 16.0f;
    /** @brief 字体粗细请求，通常 400 正常、700 粗体。 */
    int fontWeight = 400;
    /** @brief UTF-8 显示文本颜色。 */
    Color textColor = {1.0f, 1.0f, 1.0f, 1.0f};
    /** @brief 文本排版逻辑宽度；0 不显式限制。 */
    float maxWidth = 0.0f;
    /** @brief 是否按可用排版宽度换行。 */
    bool wrap = false;
    /** @brief 文本水平对齐方式。 */
    HorizontalAlign horizontalAlign = HorizontalAlign::Left;
    /** @brief 文本垂直对齐方式。 */
    VerticalAlign verticalAlign = VerticalAlign::Top;
    /** @brief 逻辑行高；0 使用字号推导的默认值。 */
    float lineHeight = 0.0f;
    /** @brief 超出文本区域时的显示、裁剪或省略策略。 */
    core::overflow overflow = core::overflow::Visible;
    /** @brief 最大显示行数；0 不限行，不自动开启 wrap。 */
    int maxLines = 0;

    /** @brief 图片文件或 URL 来源。 */
    std::string imageSource;
    /** @brief 共享拥有的动态帧通道。 */
    std::shared_ptr<core::render::ImageStream> imageStream;
    /** @brief 保持外部 GPU 图像有效的共享引用。 */
    std::shared_ptr<const core::render::GpuImage> gpuImage;
    /** @brief 同一 GPU 图像内容变化版本。 */
    std::uint64_t gpuImageRevision = 0;
    /** @brief SVG 源文档。 */
    std::string svgSource;
    /** @brief 是否纵向翻转图像。 */
    bool imageFlipVertically = false;
    /** @brief 图像铺放与纵横比策略。 */
    ImageFit imageFit = ImageFit::Cover;
    /** @brief 是否指定了独立 cover 裁剪窗口。 */
    bool imageHasCoverViewport = false;
    /** @brief cover 裁剪窗口逻辑尺寸。 */
    Vec2 imageCoverViewportSize;
    /** @brief cover 裁剪窗口相对图像区域的逻辑偏移。 */
    Vec2 imageCoverViewportOffset;

    /** @brief Shadertoy pass graph 配置。 */
    core::render::ShaderToyGraph shaderToyGraph;
    /** @brief Shadertoy 离屏分辨率倍率。 */
    float shaderToyResolutionScale = 1.0f;
    /** @brief Shadertoy 时间倍率。 */
    float shaderToyTimeScale = 1.0f;
    /** @brief 是否暂停 Shadertoy 时间推进。 */
    bool shaderToyPaused = false;
    /** @brief 变化时重置反馈状态的键。 */
    std::uint64_t shaderToyResetKey = 0;
    /** @brief Shadertoy 校验和编译错误回调。 */
    std::function<void(const core::render::ShaderToyError&)> onShaderToyError;

    /** @brief 是否参与指针交互命中。 */
    bool interactive = false;
    /** @brief 是否可接受键盘焦点。 */
    bool focusable = false;
    /** @brief 是否参与 Tab 焦点顺序。 */
    bool tabStop = true;
    /** @brief 是否形成子树焦点作用域。 */
    bool focusScope = false;
    /** @brief 是否从语义快照隐藏。 */
    bool accessibleHidden = false;
    /** @brief 语义角色配置。 */
    AccessibleRole accessibleRole = AccessibleRole::None;
    /** @brief 语义名称，不应依赖视觉装饰理解。 */
    std::string accessibleName;
    /** @brief 语义值；密码输入不暴露原文。 */
    std::string accessibleValue;
    /** @brief 语义勾选状态。 */
    bool accessibleChecked = false;
    /** @brief 语义选择状态。 */
    bool accessibleSelected = false;
    /** @brief 语义展开状态。 */
    bool accessibleExpanded = false;
    /** @brief 同组焦点导航标记。 */
    std::string focusGroup;
    /** @brief 聚焦后是否接受默认激活动作。 */
    bool activateOnFocus = true;
    /** @brief 绑定作用域的关闭请求回调。 */
    std::function<void()> onDismiss;
    /** @brief 按下时是否保留已有键盘焦点。 */
    bool preserveFocusOnPress = false;
    /** @brief 禁用状态标记。 */
    bool disabled = false;
    /** @brief 可触发本节点交互的按钮集合。 */
    PointerButtons acceptedButtons = PointerButton::Left;
    /** @brief 开始拖动前的最小逻辑距离。 */
    float dragThreshold = 2.0f;
    /** @brief 布局或视觉变换命中策略。 */
    HitTestMode hitTestMode = HitTestMode::Layout;
    /** @brief 是否显式提供了 IME 定位区域。 */
    bool hasImeRect = false;
    /** @brief 相对节点的 IME 逻辑定位矩形。 */
    Rect imeRect;
    /** @brief 指针命中该交互节点时请求的光标形状。 */
    CursorShape cursor = CursorShape::Arrow;
    /** @brief 悬停状态填充颜色。 */
    Color hoverColor = {1.0f, 1.0f, 1.0f, 1.0f};
    /** @brief 按下状态填充颜色。 */
    Color pressedColor = {1.0f, 1.0f, 1.0f, 1.0f};
    /** @brief 是否提供正常、悬停和按下颜色。 */
    bool hasStateColors = false;
    /** @brief 未显式提供悬停色时，随普通填充色更新。 */
    bool inheritHoverColor = false;
    /** @brief 未显式提供按下色时，沿用悬停色或普通填充色。 */
    bool inheritPressedColor = false;
    /** @brief 是否对状态颜色进行平滑过渡。 */
    bool smoothStateColors = true;
    /** @brief 绑定点击回调；回调被保存，在 Runtime 派发时调用。 */
    std::function<void()> onClick;
    /** @brief 绑定被接受的指针按下回调。 */
    std::function<void(const PointerEvent&, const Rect&)> onPress;
    /** @brief 绑定捕获指针释放回调。 */
    std::function<void(const PointerEvent&, const Rect&)> onRelease;
    /** @brief 绑定指针移动回调；bool 返回值用于报告是否处理。 */
    std::function<bool(const PointerEvent&, const Rect&)> onMove;
    /** @brief 绑定上下文菜单请求；事件中包含指针位置与按钮。 */
    std::function<void(const PointerEvent&, const Rect&)> onContextMenu;
    /** @brief 指针悬停状态改变通知。 */
    std::function<void(bool)> onHoverChanged;
    /** @brief 绑定键盘焦点获得或失去的通知。 */
    std::function<void(bool)> onFocusChanged;
    /** @brief 绑定键盘逻辑键回调；文字与 IME 输入走独立接口。 */
    std::function<bool(const KeyEvent&)> onKeyEvent;
    /** @brief 绑定文字、粘贴与 IME 输入回调，不用于处理逻辑键。 */
    std::function<void(const TextInputEvent&)> onTextInput;
    /** @brief 绑定滚轮或触摸滚动回调。 */
    std::function<void(const ScrollEvent&)> onScroll;
    /** @brief 绑定多指平移、缩放和旋转手势回调。 */
    std::function<void(const GestureEvent&)> onGesture;
    /** @brief 绑定外部文件拖入回调；事件坐标与 Rect 均为像素单位。 */
    std::function<void(const FileDropEvent&, const Rect&)> onFileDrop;
    /** @brief 绑定 Runtime 滚动偏移变化通知。 */
    std::function<void(float)> onScrollOffsetChanged;
    /** @brief 绑定双精度 Runtime 滚动偏移变化通知。 */
    std::function<void(double)> onPreciseScrollOffsetChanged;
    /** @brief 绑定拖动回调；捕获按钮与增量由事件携带。 */
    std::function<void(const DragEvent&)> onDrag;
    /** @brief 绑定定时触发回调；间隔使用秒。 */
    std::function<void()> onTimer;
    /** @brief 注册每帧更新回调；参数为本帧秒数，启用时会持续请求更新。 */
    std::function<void(float)> onFrame;
    /** @brief 定时回调间隔秒数。 */
    float timerSeconds = 0.0f;
    /** @brief 提供 hover 和按压状态的交互来源 id。 */
    std::string visualStateSourceId;
    /** @brief 提供悬停状态的交互节点 id。 */
    std::string hoverOpacitySourceId;
    /** @brief 指针变换的交互来源 id。 */
    std::string pointerRuntimeSourceId;
    /** @brief 组件所属的稳定滚动状态 id。 */
    std::string scrollStateId;
    /** @brief 驱动内容平移的滚动状态 id。 */
    std::string scrollContentSourceId;
    /** @brief 虚拟内容全局坐标原点；先与大偏移相减再转为绘制坐标。 */
    double scrollContentOrigin = 0.0;
    /** @brief 接收拖动输入的滚动状态 id。 */
    std::string scrollDragSourceId;
    /** @brief 驱动滚动条滑块位置的状态 id。 */
    std::string scrollThumbSourceId;
    /** @brief Runtime 滚动变化时是否重新组合子内容。 */
    bool composeOnScrollOffsetChange = false;
    /** @brief Runtime 滑块状态 id。 */
    std::string sliderStateId;
    /** @brief 接收指针输入的 Runtime 滑块 id。 */
    std::string sliderInputSourceId;
    /** @brief 驱动填充长度的 Runtime 滑块 id。 */
    std::string sliderFillSourceId;
    /** @brief 驱动旋钮位置的 Runtime 滑块 id。 */
    std::string sliderKnobSourceId;
    /** @brief 按压状态视觉缩放系数。 */
    float pressedScale = 1.0f;
    /** @brief 非悬停时目标不透明度。 */
    float hoverHiddenOpacity = 0.0f;
    /** @brief 悬停时目标不透明度。 */
    float hoverVisibleOpacity = 1.0f;
    /** @brief 指针驱动变换的强度。 */
    float pointerRuntimeAmount = 0.0f;
    /** @brief 指针驱动的最大 X 轴旋转弧度。 */
    float pointerRuntimeMaxRotateX = 0.0f;
    /** @brief 指针驱动的最大 Y 轴旋转弧度。 */
    float pointerRuntimeMaxRotateY = 0.0f;
    /** @brief 指针进入时的视觉缩放。 */
    float pointerRuntimeHoverScale = 1.0f;
    /** @brief 是否由指针驱动平移。 */
    Vec2 pointerRuntimeTranslate = {0.0f, 0.0f};
    /** @brief 当前纵向逻辑滚动偏移。 */
    double scrollOffset = 0.0;
    /** @brief 允许的最大纵向逻辑滚动偏移。 */
    double scrollMaxOffset = 0.0;
    /** @brief 滚动一步对应的逻辑距离。 */
    float scrollStep = 48.0f;
    /** @brief 拖动映射可移动逻辑距离。 */
    float scrollDragTravel = 0.0f;
    /** @brief 滚动条滑块可移动逻辑距离。 */
    float scrollThumbTravel = 0.0f;
    /** @brief 归一化滑块当前值，0..1。 */
    float sliderValue = 0.0f;
    /** @brief 归一化滑块步长，0 为连续值。 */
    float sliderStep = 0.0f;
    /** @brief 滑块轨道逻辑宽度。 */
    float sliderWidth = 0.0f;
    /** @brief 滑块旋钮逻辑尺寸。 */
    float sliderKnobSize = 0.0f;
    /** @brief Runtime 归一化滑块值改变回调。 */
    std::function<void(float)> onSliderValueChanged;
    /** @brief 属性变化的动画过渡配置。 */
    Transition transition;
    /** @brief 是否显式启用布局框过渡。 */
    bool explicitFrameAnimation = false;
    /** @brief 内容变化比较键；正文变化时必须同步改变。 */
    std::string dirtyKey;

    /** @brief 拥有的子节点或子菜单项目。 */
    std::vector<std::unique_ptr<Element>> children;
    /** @brief 按绘制层级排序的借用子节点列表。 */
    std::vector<const Element*> orderedChildren;
    /** @brief 子树有效的最高绘制层级。 */
    int subtreeMaxZIndex = 0;
    /** @brief 是否隔离子树 z 层级。 */
    bool stackingContext = false;
    /** @brief 绑定节点区域之外的按下通知，用于关闭弹层。 */
    std::function<void()> onOutsidePress;
    /** @brief 子树是否需要 Runtime 更新。 */
    bool subtreeNeedsUpdate = true;
    bool subtreeHasBindings = false;
    /** @brief 子树是否依赖外部视觉状态。 */
    bool subtreeHasDependentVisuals = false;
    /** @brief 子树是否含背景模糊。 */
    bool subtreeHasBackdropBlur = false;
    /** @brief 子树是否含有阻止独立保留层合并的特征。 */
    bool subtreeBlocksRetainedLayer = true;
    bool subtreeHasText = false;
    bool subtreeHasImage = false;

    /** @brief 把 DSL 元素类别映射为布局容器类型。 */
    LayoutType layoutType() const {
        if (kind == ElementKind::Row) {
            return LayoutType::Row;
        }
        if (kind == ElementKind::Column) {
            return LayoutType::Column;
        }
        if (kind == ElementKind::Flow) {
            return LayoutType::Flow;
        }
        return LayoutType::Stack;
    }
};

class Ui;
class LoaderBuilder;

/** @brief 按稳定作用域键和类型保存组件实例状态；释放作用域会销毁对应对象。 */
class StateStore {
public:
    /** @brief 按作用域键与 T 类型取得状态；首次访问默认构造并由 StateStore 拥有。 */
    template <typename T>
    T& get(const std::string& key) {
        const std::string typedKey = key + "#" + stateTypeKey<T>();
        auto it = entries_.find(typedKey);
        if (it == entries_.end()) {
            auto entry = std::make_unique<StateEntry<T>>();
            T* value = &entry->value;
            entries_.emplace(typedKey, std::move(entry));
            return *value;
        }
        return static_cast<StateEntry<T>*>(it->second.get())->value;
    }

    /** @brief 销毁给定作用域前缀下保存的状态与子作用域。 */
    void releasePrefix(const std::string& prefix) {
        if (prefix.empty()) {
            return;
        }
        const std::string childPrefix = prefix + ".";
        const std::string statePrefix = prefix + "#";
        for (auto it = entries_.begin(); it != entries_.end(); ) {
            const std::string& key = it->first;
            if (key == prefix ||
                key.rfind(childPrefix, 0) == 0 ||
                key.rfind(statePrefix, 0) == 0) {
                it = entries_.erase(it);
            } else {
                ++it;
            }
        }
    }

    /** @brief 移除当前容器或状态存储的全部内容。 */
    void clear() {
        entries_.clear();
    }

private:
    struct StateEntryBase {
        virtual ~StateEntryBase() = default;
    };

    template <typename T>
    struct StateEntry : StateEntryBase {
        T value;
    };

    template <typename T>
    static std::string stateTypeKey() {
        static int token = 0;
        return std::to_string(reinterpret_cast<std::uintptr_t>(&token));
    }

    std::unordered_map<std::string, std::unique_ptr<StateEntryBase>> entries_;
};

/** @brief DSL 通用属性构建器；借用 Ui 与元素，不拥有二者，返回派生构建器以支持链式调用。 */
template <typename Derived>
class BuilderBase {
public:
    /** @brief 将子树内部层级限制在当前节点内；父容器仅使用此节点的 zIndex 排序。 */
    Derived& stackingContext(bool value = true) {
        element_->stackingContext = value;
        return self();
    }
    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    Derived& x(float value) {
        element_->hasX = true;
        element_->x = value;
        return self();
    }

    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    Derived& y(float value) {
        element_->hasY = true;
        element_->y = value;
        return self();
    }

    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    Derived& position(float xValue, float yValue) {
        element_->hasX = true;
        element_->hasY = true;
        element_->x = xValue;
        element_->y = yValue;
        return self();
    }

    /** @brief 指定固定逻辑宽度，不自动裁剪超出的绘制内容。 */
    Derived& width(float value) {
        element_->width = SizeValue::fixed(value);
        return self();
    }

    /** @brief 指定宽度尺寸策略：固定、包裹内容或填充父布局。 */
    Derived& width(SizeValue value) {
        element_->width = value;
        return self();
    }

    /** @brief 指定固定逻辑高度，不自动裁剪超出的绘制内容。 */
    Derived& height(float value) {
        element_->height = SizeValue::fixed(value);
        return self();
    }

    /** @brief 指定高度尺寸策略：固定、包裹内容或填充父布局。 */
    Derived& height(SizeValue value) {
        element_->height = value;
        return self();
    }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    Derived& size(float widthValue, float heightValue) {
        element_->width = SizeValue::fixed(widthValue);
        element_->height = SizeValue::fixed(heightValue);
        return self();
    }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    Derived& size(SizeValue widthValue, SizeValue heightValue) {
        element_->width = widthValue;
        element_->height = heightValue;
        return self();
    }

    /** @brief 宽高都使用父布局分配的可用空间。 */
    Derived& fill() {
        element_->width = SizeValue::fill();
        element_->height = SizeValue::fill();
        return self();
    }

    /** @brief 宽高按内容测量，不自动裁剪超出区域的绘制。 */
    Derived& wrapContent() {
        element_->width = SizeValue::wrapContent();
        element_->height = SizeValue::wrapContent();
        return self();
    }

    /** @brief 设置外边距；四边使用同一逻辑距离。 */
    Derived& margin(float value) {
        element_->margin = EdgeInsets::all(std::max(0.0f, value));
        return self();
    }

    /** @brief 设置外边距；参数依次为水平、垂直距离。 */
    Derived& margin(float horizontal, float vertical) {
        element_->margin = {
            std::max(0.0f, horizontal),
            std::max(0.0f, vertical),
            std::max(0.0f, horizontal),
            std::max(0.0f, vertical)
        };
        return self();
    }

    /** @brief 设置外边距；参数依次为左、上、右、下距离。 */
    Derived& margin(float left, float top, float right, float bottom) {
        element_->margin = {
            std::max(0.0f, left),
            std::max(0.0f, top),
            std::max(0.0f, right),
            std::max(0.0f, bottom)
        };
        return self();
    }

    /** @brief 指定同一布局行或列中相邻内容的逻辑间距。 */
    Derived& gap(float value) {
        element_->spacing = std::max(0.0f, value);
        return self();
    }

    /** @brief 指定 Flow 相邻行的逻辑间距。 */
    Derived& lineGap(float value) {
        element_->lineSpacing = std::max(0.0f, value);
        return self();
    }

    /** @brief 设置内边距；四边使用同一逻辑距离。 */
    Derived& padding(float value) {
        element_->padding = EdgeInsets::all(std::max(0.0f, value));
        return self();
    }

    /** @brief 设置内边距；参数依次为水平、垂直距离。 */
    Derived& padding(float horizontal, float vertical) {
        element_->padding = {
            std::max(0.0f, horizontal),
            std::max(0.0f, vertical),
            std::max(0.0f, horizontal),
            std::max(0.0f, vertical)
        };
        return self();
    }

    /** @brief 设置内边距；参数依次为左、上、右、下距离。 */
    Derived& padding(float left, float top, float right, float bottom) {
        element_->padding = {
            std::max(0.0f, left),
            std::max(0.0f, top),
            std::max(0.0f, right),
            std::max(0.0f, bottom)
        };
        return self();
    }

    /** @brief 设置主轴对齐；Row 为横向，Column 为纵向。 */
    Derived& justifyContent(Align value) {
        element_->mainAlign = value;
        return self();
    }

    /** @brief 设置交叉轴对齐；Row 为纵向，Column 为横向。 */
    Derived& alignItems(Align value) {
        element_->crossAlign = value;
        return self();
    }

    /** @brief 同时指定主轴与交叉轴对齐，不改变子项尺寸。 */
    Derived& align(Align main, Align cross) {
        element_->mainAlign = main;
        element_->crossAlign = cross;
        return self();
    }

    /** @brief 设置布局最小逻辑宽度。 */
    Derived& minWidth(float value) {
        element_->minLayoutWidth = std::max(0.0f, value);
        return self();
    }

    /** @brief 设置布局最小逻辑高度。 */
    Derived& minHeight(float value) {
        element_->minLayoutHeight = std::max(0.0f, value);
        return self();
    }

    /** @brief 限制布局的最小宽高；数值使用逻辑单位。 */
    Derived& minSize(float widthValue, float heightValue) {
        element_->minLayoutWidth = std::max(0.0f, widthValue);
        element_->minLayoutHeight = std::max(0.0f, heightValue);
        return self();
    }

    /** @brief 限制布局最大逻辑宽度；非正值表示不限制。 */
    Derived& maxWidth(float value) {
        element_->maxLayoutWidth = std::max(0.0f, value);
        return self();
    }

    /** @brief 设置布局最大逻辑高度；非正值表示不设置上限。 */
    Derived& maxHeight(float value) {
        element_->maxLayoutHeight = std::max(0.0f, value);
        return self();
    }

    /** @brief 限制布局的最大宽高；0 表示对应方向不设置上限。 */
    Derived& maxSize(float widthValue, float heightValue) {
        element_->maxLayoutWidth = std::max(0.0f, widthValue);
        element_->maxLayoutHeight = std::max(0.0f, heightValue);
        return self();
    }

    /** @brief 按权重分配父 Row/Column 主轴上的剩余空间。 */
    Derived& flexGrow(float value = 1.0f) {
        element_->flexGrow = std::max(0.0f, value);
        return self();
    }

    /** @brief 按权重收缩父布局主轴空间；0 不参与收缩。 */
    Derived& flexShrink(float value = 1.0f) {
        element_->flexShrink = std::max(0.0f, value);
        return self();
    }

    /** @brief 同时设置主轴空间的扩张与收缩权重。 */
    Derived& flex(float grow, float shrink = 1.0f) {
        element_->flexGrow = std::max(0.0f, grow);
        element_->flexShrink = std::max(0.0f, shrink);
        return self();
    }

    /** @brief 脱离父容器的流式测量；适合叠放背景和弹层。 */
    Derived& ignoreLayout(bool value = true) {
        element_->ignoreLayout = value;
        return self();
    }

    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    Derived& zIndex(int value) {
        element_->zIndex = value;
        return self();
    }

    /** @brief 按自身布局框裁剪自身及子树的绘制和命中区域。 */
    Derived& clip(bool value = true) {
        element_->clip = value;
        return self();
    }

    /** @brief 设置按压时的视觉缩放系数，1 不缩放。 */
    Derived& pressedScale(float value) {
        element_->pressedScale = std::clamp(value, 0.80f, 1.0f);
        return self();
    }

    /** @brief 开启本节点的指针交互命中。 */
    Derived& interactive(bool value = true) {
        element_->interactive = value;
        if (value) {
            element_->cursor = CursorShape::Hand;
        }
        return self();
    }

    // Participate in hit testing without implying an action or hand cursor.
    // Use for transparent modal/popup surfaces that intentionally block input
    // from reaching the content behind them.
    /** @brief 使节点拦截指针命中，避免事件穿透到下层。 */
    Derived& blockPointer(bool value = true) {
        element_->interactive = value;
        if (value) {
            element_->cursor = CursorShape::Arrow;
        }
        return self();
    }

    /** @brief 允许节点获得键盘焦点。 */
    Derived& focusable(bool value = true) {
        element_->focusable = value;
        element_->interactive = value || element_->interactive;
        return self();
    }

    /** @brief 按下该交互节点时保留已有键盘焦点。 */
    Derived& preserveFocusOnPress(bool value = true) {
        element_->preserveFocusOnPress = value;
        return self();
    }

    /** @brief 设置控件语义，name 应描述用途而非装饰图标。 */
    Derived& accessible(AccessibleRole role, std::string name, std::string value = {}) {
        element_->accessibleRole = role;
        element_->accessibleName = std::move(name);
        element_->accessibleValue = std::move(value);
        return self();
    }
    /** @brief 设置语义快照中的勾选状态。 */
    Derived& accessibleChecked(bool value) { element_->accessibleChecked = value; return self(); }
    /** @brief 设置语义快照中的选择状态。 */
    Derived& accessibleSelected(bool value) { element_->accessibleSelected = value; return self(); }
    /** @brief 设置面向辅助技术的控件名称，避免仅依赖图标或占位符。 */
    Derived& accessibleName(std::string value) { element_->accessibleName = std::move(value); return self(); }
    /** @brief 设置语义快照中的展开状态。 */
    Derived& accessibleExpanded(bool value) { element_->accessibleExpanded = value; return self(); }
    /** @brief 从语义快照中隐藏本节点。 */
    Derived& accessibleHidden(bool value = true) { element_->accessibleHidden = value; return self(); }
    /** @brief 排除 Tab 停靠，不影响鼠标交互。 */
    Derived& tabStop(bool value) { element_->tabStop = value; return self(); }
    /** @brief 标记同组焦点导航节点，名称在页面内保持稳定。 */
    Derived& focusGroup(const std::string& id);
    /** @brief 方向键切换 focusGroup 成员时是否激活；菜单应关闭，单选组选项保持开启。 */
    Derived& activateOnFocus(bool value) { element_->activateOnFocus = value; return self(); }
    /** @brief 活动 scope 约束键盘焦点；关闭后恢复之前的焦点。 */
    Derived& focusScope(bool value = true) { element_->focusScope = value; return self(); }
    /** @brief 绑定作用域的关闭请求回调。 */
    Derived& onDismiss(std::function<void()> callback) { element_->onDismiss = std::move(callback); return self(); }
    /** @brief 点击目标位于整个子树之外时调用；不吞掉目标控件的正常点击。 */
    Derived& onOutsidePress(std::function<void()> callback) { element_->onOutsidePress = std::move(callback); return self(); }

    /** @brief 指定 IME 候选框定位区域；使用节点局部逻辑坐标。 */
    Derived& imeRect(float xValue, float yValue, float widthValue, float heightValue) {
        element_->hasImeRect = true;
        element_->imeRect = {
            xValue,
            yValue,
            std::max(0.0f, widthValue),
            std::max(0.0f, heightValue)
        };
        return self();
    }

    /** @brief 设置禁用状态，阻止该控件的正常用户操作。 */
    Derived& disabled(bool value = true) {
        element_->disabled = value;
        return self();
    }

    /** @brief 指定指针悬停在交互节点上时的光标形状。 */
    Derived& cursor(CursorShape value) {
        element_->cursor = value;
        return self();
    }

    /** @brief 选择布局框命中、视觉变换命中或不命中。 */
    Derived& hitTestMode(HitTestMode value) {
        element_->hitTestMode = value;
        return self();
    }

    /** @brief 按视觉变换后的区域命中；默认命中仍使用布局框。 */
    Derived& transformedHitTest(bool value = true) {
        element_->hitTestMode = value ? HitTestMode::Transformed : HitTestMode::Layout;
        return self();
    }

    /** @brief 设置不透明度；0 为透明，1 为完全不透明。 */
    Derived& opacity(float value) {
        element_->opacity = std::clamp(value, 0.0f, 1.0f);
        return self();
    }

    /** @brief 设置视觉平移，不改变父布局分配的空间。 */
    Derived& translate(float xValue, float yValue) {
        element_->transform.translate = {xValue, yValue};
        return self();
    }

    /** @brief 设置三维视觉平移，不改变布局尺寸。 */
    Derived& translate3d(float xValue, float yValue, float zValue) {
        element_->transform.translate = {xValue, yValue};
        element_->transform.translateZ = zValue;
        return self();
    }

    /** @brief 设置横向视觉平移，不重新排列兄弟节点。 */
    Derived& translateX(float value) {
        element_->transform.translate.x = value;
        return self();
    }

    /** @brief 设置纵向视觉平移，不重新排列兄弟节点。 */
    Derived& translateY(float value) {
        element_->transform.translate.y = value;
        return self();
    }

    /** @brief 设置深度方向视觉平移；配合透视变换使用。 */
    Derived& translateZ(float value) {
        element_->transform.translateZ = value;
        return self();
    }

    /** @brief 设置缩放系数；1 表示原尺寸。 */
    Derived& scale(float value) {
        element_->transform.scale = {value, value};
        return self();
    }

    /** @brief 设置缩放系数；1 表示原尺寸。 */
    Derived& scale(float xValue, float yValue) {
        element_->transform.scale = {xValue, yValue};
        return self();
    }

    /** @brief 设置平面视觉旋转，角度使用弧度。 */
    Derived& rotate(float radians) {
        element_->transform.rotate = radians;
        return self();
    }

    /** @brief 设置绕 X 轴的视觉旋转，使用弧度。 */
    Derived& rotateX(float radians) {
        element_->transform.rotateX = radians;
        return self();
    }

    /** @brief 设置绕 Y 轴的视觉旋转，使用弧度。 */
    Derived& rotateY(float radians) {
        element_->transform.rotateY = radians;
        return self();
    }

    /** @brief 设置绕 Z 轴的视觉旋转，使用弧度。 */
    Derived& rotateZ(float radians) {
        element_->transform.rotate = radians;
        return self();
    }

    /** @brief 设置透视距离，配合三维视觉变换使用。 */
    Derived& perspective(float value) {
        element_->transform.perspective = std::max(0.0f, value);
        return self();
    }

    /** @brief 设置变换原点相对布局框的比例坐标。 */
    Derived& transformOrigin(float xValue, float yValue) {
        element_->transform.origin = {xValue, yValue};
        return self();
    }

    /** @brief 控制 hover 与 press 状态颜色是否平滑过渡。 */
    Derived& smoothStates(bool value = true) {
        element_->smoothStateColors = value;
        return self();
    }

    /** @brief 关闭状态颜色平滑，在状态变化时立即切换。 */
    Derived& instantStates() {
        element_->smoothStateColors = false;
        return self();
    }

    /** @brief 绑定点击回调；回调被保存，在 Runtime 派发时调用。 */
    Derived& onClick(std::function<void()> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onClick = std::move(callback);
        if (element_->onClick) {
            element_->focusable = true;
            if (element_->accessibleRole == AccessibleRole::None) element_->accessibleRole = AccessibleRole::Button;
        }
        return self();
    }

    /** @brief 绑定被接受的指针按下回调。 */
    Derived& onPress(std::function<void(const PointerEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onPress = std::move(callback);
        return self();
    }

    /** @brief 绑定捕获指针释放回调。 */
    Derived& onRelease(std::function<void(const PointerEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onRelease = std::move(callback);
        return self();
    }

    /** @brief 绑定指针移动回调；bool 返回值用于报告是否处理。 */
    Derived& onMove(std::function<bool(const PointerEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onMove = std::move(callback);
        return self();
    }

    /** @brief 绑定指针移动通知，回调执行后按已处理事件上报。 */
    template <typename Callback,
              typename = std::enable_if_t<!std::is_convertible_v<Callback, std::function<bool(const PointerEvent&, const Rect&)>>>>
    Derived& onMove(Callback callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onMove = [callback = std::move(callback)](const PointerEvent& event, const Rect& bounds) mutable {
            callback(event, bounds);
            return true;
        };
        return self();
    }

    /** @brief 绑定上下文菜单请求；事件中包含指针位置与按钮。 */
    Derived& onContextMenu(std::function<void(const PointerEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->cursor = CursorShape::Hand;
        element_->onContextMenu = std::move(callback);
        return self();
    }

    /** @brief 绑定悬停状态变化回调，参数表示是否进入。 */
    Derived& onHover(std::function<void(bool)> callback) {
        element_->interactive = true;
        element_->onHoverChanged = std::move(callback);
        return self();
    }

    /** @brief 绑定键盘焦点获得或失去的通知。 */
    Derived& onFocusChanged(std::function<void(bool)> callback) {
        element_->focusable = true;
        element_->interactive = true;
        element_->onFocusChanged = std::move(callback);
        return self();
    }

    /** @brief 指定允许触发交互的鼠标按钮集合；默认接受左键。 */
    Derived& acceptedButtons(PointerButtons buttons) {
        element_->interactive = true;
        element_->acceptedButtons = buttons;
        return self();
    }

    /** @brief 指定识别拖动前的最小逻辑距离。 */
    Derived& dragThreshold(float value) {
        element_->dragThreshold = std::max(0.0f, value);
        return self();
    }

    /** @brief 绑定键盘逻辑键回调；文字与 IME 输入走独立接口。 */
    Derived& onKeyEvent(std::function<bool(const KeyEvent&)> callback) {
        element_->focusable = true;
        element_->interactive = true;
        element_->onKeyEvent = std::move(callback);
        return self();
    }

    /** @brief 绑定文字、粘贴与 IME 输入回调，不用于处理逻辑键。 */
    Derived& onTextInput(std::function<void(const TextInputEvent&)> callback) {
        element_->focusable = true;
        element_->interactive = true;
        element_->onTextInput = std::move(callback);
        return self();
    }

    /** @brief 绑定滚轮或触摸滚动回调。 */
    Derived& onScroll(std::function<void(const ScrollEvent&)> callback) {
        element_->interactive = true;
        element_->onScroll = std::move(callback);
        return self();
    }

    /** @brief 绑定多指平移、缩放和旋转手势回调。 */
    Derived& onGesture(std::function<void(const GestureEvent&)> callback) {
        element_->interactive = true;
        element_->onGesture = std::move(callback);
        return self();
    }

    /** @brief 绑定外部文件拖入回调；事件坐标与传入的 Rect 均为像素单位。 */
    Derived& onFileDrop(std::function<void(const FileDropEvent&, const Rect&)> callback) {
        element_->interactive = true;
        element_->onFileDrop = std::move(callback);
        return self();
    }

    /** @brief 绑定 Runtime 滚动偏移变化通知。 */
    Derived& onScrollOffsetChanged(std::function<void(float)> callback) {
        element_->interactive = true;
        element_->onScrollOffsetChanged = std::move(callback);
        return self();
    }

    /** @brief 绑定双精度滚动偏移通知，适用于超长内容。 */
    Derived& onPreciseScrollOffsetChanged(std::function<void(double)> callback) {
        element_->interactive = true;
        element_->onPreciseScrollOffsetChanged = std::move(callback);
        return self();
    }

    /** @brief 指定滚动位置变化是否请求重新组合子内容。 */
    Derived& composeOnScrollOffsetChange(bool value = true) {
        element_->composeOnScrollOffsetChange = value;
        return self();
    }

    /** @brief 绑定拖动回调；捕获按钮与增量由事件携带。 */
    Derived& onDrag(std::function<void(const DragEvent&)> callback) {
        element_->interactive = true;
        element_->onDrag = std::move(callback);
        return self();
    }

    /** @brief 绑定定时触发回调；间隔使用秒。 */
    Derived& onTimer(float seconds, std::function<void()> callback) {
        element_->timerSeconds = std::max(0.0f, seconds);
        element_->onTimer = std::move(callback);
        return self();
    }

    /** @brief 注册每帧更新回调；参数为本帧秒数，启用时会持续请求更新。 */
    Derived& onFrame(std::function<void(float)> callback) {
        element_->onFrame = std::move(callback);
        return self();
    }

    /** @brief 借用指定交互节点的状态驱动视觉反馈，避免重复建立交互区域。 */
    Derived& visualStateFrom(const std::string& id, float pressedScaleValue = 0.965f);
    /** @brief 根据指定节点的 hover 状态驱动透明度。 */
    Derived& hoverOpacityFrom(const std::string& id, float hiddenOpacity = 0.0f, float visibleOpacity = 1.0f);
    /** @brief 让 Runtime 根据指针状态更新视觉变换，避免每次移动重新 compose。 */
    Derived& runtimePointerTransformFrom(const std::string& id,
                                         float maxRotateXRadians = 0.0f,
                                         float maxRotateYRadians = 0.0f,
                                         float hoverScale = 1.0f,
                                         float maxTranslateX = 0.0f,
                                         float maxTranslateY = 0.0f);
    /** @brief 让 Runtime 从指定指针区域计算倾斜反馈。 */
    Derived& runtimePointerTiltFrom(const std::string& id, float maxTiltRadians, float hoverScale = 1.0f);
    /** @brief 声明 Runtime 管理的滚动偏移、上限与步长。 */
    Derived& scrollState(const std::string& id, double offset, double maxOffset, float step = 48.0f);
    /** @brief 让内容位置跟随指定 Runtime 滚动状态。 */
    Derived& scrollContentFrom(const std::string& id, double origin = 0.0);
    /** @brief 将指针拖动映射为指定滚动状态的偏移。 */
    Derived& scrollDragFrom(const std::string& id, float travel);
    /** @brief 让滚动条滑块位置跟随指定 Runtime 状态；travel 为可移动逻辑距离。 */
    Derived& scrollThumbFrom(const std::string& id, float travel);
    /** @brief 声明 Runtime 滑块状态；value 与回调值使用 0..1。 */
    Derived& sliderState(const std::string& id,
                         float value,
                         float width,
                         float knobSize,
                         std::function<void(float)> callback = {}, float step = 0.0f);
    /** @brief 将当前区域的指针位置映射为指定 Runtime 滑块值。 */
    Derived& sliderInputFrom(const std::string& id);
    /** @brief 让填充长度跟随指定 Runtime 滑块值。 */
    Derived& sliderFillFrom(const std::string& id);
    /** @brief 让旋钮位置跟随指定 Runtime 滑块值。 */
    Derived& sliderKnobFrom(const std::string& id);

    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    Derived& transition(const Transition& value) {
        element_->transition = value;
        return self();
    }

    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    Derived& transition(float durationSeconds, Ease ease = Ease::OutCubic) {
        element_->transition = Transition::make(durationSeconds, ease);
        return self();
    }

    /** @brief 指定内容变化键；键不变时允许复用内容缓存，正文改变必须更新键。 */
    Derived& dirtyKey(std::string value) {
        element_->dirtyKey = std::move(value);
        return self();
    }

    /** @brief 选择参与过渡的属性位集合。 */
    Derived& animate(AnimProperty property) {
        element_->transition.enabled = true;
        element_->transition.properties = property;
        if (hasAnimProperty(property, AnimProperty::Frame)) {
            element_->explicitFrameAnimation = true;
        }
        return self();
    }

    /** @brief 注册子内容组合函数；捕获的引用须在函数执行时仍有效。 */
    template <typename Fn>
    Derived& content(Fn&& compose);

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {}

protected:
    BuilderBase(Ui& ui, Element* element) : ui_(&ui), element_(element) {}

    Derived& self() {
        return static_cast<Derived&>(*this);
    }

    Ui* ui_ = nullptr;
    Element* element_ = nullptr;
};

/** @brief 形状视觉属性构建器；与具体图元共享填充、边框和变换配置。 */
template <typename Derived>
class ShapeBuilderBase : public BuilderBase<Derived> {
public:
    using BuilderBase<Derived>::BuilderBase;

    /** @brief 指定当前图元颜色；分量使用 0..1 的 RGBA。 */
    Derived& color(const Color& value) {
        this->element_->color = value;
        return this->self();
    }

    /** @brief 指定渐变颜色与方向。 */
    Derived& gradient(const Gradient& value) {
        this->element_->gradient = value;
        return this->self();
    }

    /** @brief 指定渐变颜色与方向。 */
    Derived& gradient(const Color& start, const Color& end, GradientDirection direction = GradientDirection::Vertical) {
        this->element_->gradient = {true, start, end, direction};
        return this->self();
    }

    /** @brief 设置圆角的逻辑半径。 */
    Derived& radius(float value) {
        this->element_->radius = std::max(0.0f, value);
        return this->self();
    }

    /** @brief 设置边框宽度与颜色；宽度使用逻辑单位。 */
    Derived& border(float widthValue, const Color& colorValue) {
        this->element_->border = {std::max(0.0f, widthValue), colorValue};
        return this->self();
    }

    /** @brief 设置边框宽度与颜色；宽度使用逻辑单位。 */
    Derived& border(const Border& value) {
        this->element_->border = value;
        return this->self();
    }

    /** @brief 设置外阴影；模糊、偏移与扩张均使用逻辑单位。 */
    Derived& shadow(float blur, float offsetY, const Color& colorValue) {
        this->element_->shadow = {true, {0.0f, offsetY}, std::max(0.0f, blur), 0.0f, colorValue, false};
        return this->self();
    }

    /** @brief 设置外阴影；模糊、偏移与扩张均使用逻辑单位。 */
    Derived& shadow(float blur, float offsetX, float offsetY, const Color& colorValue) {
        this->element_->shadow = {true, {offsetX, offsetY}, std::max(0.0f, blur), 0.0f, colorValue, false};
        return this->self();
    }

    /** @brief 设置向形状内部绘制的阴影。 */
    Derived& insetShadow(float blur, float offsetY, const Color& colorValue) {
        this->element_->shadow = {true, {0.0f, offsetY}, std::max(0.0f, blur), 0.0f, colorValue, true};
        return this->self();
    }

    /** @brief 设置向形状内部绘制的阴影。 */
    Derived& insetShadow(float blur, float offsetX, float offsetY, const Color& colorValue) {
        this->element_->shadow = {true, {offsetX, offsetY}, std::max(0.0f, blur), 0.0f, colorValue, true};
        return this->self();
    }

    /** @brief 设置外阴影；模糊、偏移与扩张均使用逻辑单位。 */
    Derived& shadow(const Shadow& value) {
        this->element_->shadow = value;
        return this->self();
    }

    /** @brief 设置模糊半径；使用逻辑单位。 */
    Derived& blur(float value) {
        this->element_->blur = std::max(0.0f, value);
        return this->self();
    }

    /** @brief 设置不透明度；0 为透明，1 为完全不透明。 */
    Derived& opacity(float value) {
        this->element_->opacity = std::clamp(value, 0.0f, 1.0f);
        return this->self();
    }

    /** @brief 设置视觉平移，不改变父布局分配的空间。 */
    Derived& translate(float xValue, float yValue) {
        this->element_->transform.translate = {xValue, yValue};
        return this->self();
    }

    /** @brief 设置三维视觉平移，不改变布局尺寸。 */
    Derived& translate3d(float xValue, float yValue, float zValue) {
        this->element_->transform.translate = {xValue, yValue};
        this->element_->transform.translateZ = zValue;
        return this->self();
    }

    /** @brief 设置横向视觉平移，不重新排列兄弟节点。 */
    Derived& translateX(float value) {
        this->element_->transform.translate.x = value;
        return this->self();
    }

    /** @brief 设置纵向视觉平移，不重新排列兄弟节点。 */
    Derived& translateY(float value) {
        this->element_->transform.translate.y = value;
        return this->self();
    }

    /** @brief 设置深度方向视觉平移；配合透视变换使用。 */
    Derived& translateZ(float value) {
        this->element_->transform.translateZ = value;
        return this->self();
    }

    /** @brief 设置缩放系数；1 表示原尺寸。 */
    Derived& scale(float value) {
        this->element_->transform.scale = {value, value};
        return this->self();
    }

    /** @brief 设置缩放系数；1 表示原尺寸。 */
    Derived& scale(float xValue, float yValue) {
        this->element_->transform.scale = {xValue, yValue};
        return this->self();
    }

    /** @brief 设置平面视觉旋转，角度使用弧度。 */
    Derived& rotate(float radians) {
        this->element_->transform.rotate = radians;
        return this->self();
    }

    /** @brief 设置绕 X 轴的视觉旋转，使用弧度。 */
    Derived& rotateX(float radians) {
        this->element_->transform.rotateX = radians;
        return this->self();
    }

    /** @brief 设置绕 Y 轴的视觉旋转，使用弧度。 */
    Derived& rotateY(float radians) {
        this->element_->transform.rotateY = radians;
        return this->self();
    }

    /** @brief 设置绕 Z 轴的视觉旋转，使用弧度。 */
    Derived& rotateZ(float radians) {
        this->element_->transform.rotate = radians;
        return this->self();
    }

    /** @brief 设置透视距离，配合三维视觉变换使用。 */
    Derived& perspective(float value) {
        this->element_->transform.perspective = std::max(0.0f, value);
        return this->self();
    }

    /** @brief 设置变换原点相对布局框的比例坐标。 */
    Derived& transformOrigin(float xValue, float yValue) {
        this->element_->transform.origin = {xValue, yValue};
        return this->self();
    }

    /** @brief 开启本节点的指针交互命中。 */
    Derived& interactive(bool value = true) {
        this->element_->interactive = value;
        if (value) {
            this->element_->cursor = CursorShape::Hand;
        }
        return this->self();
    }

    /** @brief 设置悬停状态的填充颜色。 */
    Derived& hoverColor(const Color& value) {
        if (!this->element_->hasStateColors) {
            this->element_->inheritPressedColor = true;
        }
        this->element_->hoverColor = value;
        this->element_->inheritHoverColor = false;
        this->element_->hasStateColors = true;
        return this->self();
    }

    /** @brief 设置按下状态的填充颜色。 */
    Derived& pressedColor(const Color& value) {
        if (!this->element_->hasStateColors) {
            this->element_->inheritHoverColor = true;
        }
        this->element_->pressedColor = value;
        this->element_->inheritPressedColor = false;
        this->element_->hasStateColors = true;
        return this->self();
    }

    /** @brief 设置正常、悬停与按下三种状态的填充颜色。 */
    Derived& states(const Color& normal, const Color& hover, const Color& pressed) {
        this->element_->color = normal;
        this->element_->hoverColor = hover;
        this->element_->pressedColor = pressed;
        this->element_->inheritHoverColor = false;
        this->element_->inheritPressedColor = false;
        this->element_->hasStateColors = true;
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        return this->self();
    }

    /** @brief 绑定点击回调；回调被保存，在 Runtime 派发时调用。 */
    Derived& onClick(std::function<void()> callback) {
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        this->element_->onClick = std::move(callback);
        if (this->element_->onClick) {
            this->element_->focusable = true;
            if (this->element_->accessibleRole == AccessibleRole::None) this->element_->accessibleRole = AccessibleRole::Button;
        }
        return this->self();
    }

    /** @brief 绑定指针移动回调；bool 返回值用于报告是否处理。 */
    Derived& onMove(std::function<bool(const PointerEvent&, const Rect&)> callback) {
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        this->element_->onMove = std::move(callback);
        return this->self();
    }

    /** @brief 绑定指针移动通知，回调执行后按已处理事件上报。 */
    template <typename Callback,
              typename = std::enable_if_t<!std::is_convertible_v<Callback, std::function<bool(const PointerEvent&, const Rect&)>>>>
    Derived& onMove(Callback callback) {
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        this->element_->onMove = [callback = std::move(callback)](const PointerEvent& event, const Rect& bounds) mutable {
            callback(event, bounds);
            return true;
        };
        return this->self();
    }

    /** @brief 绑定上下文菜单请求；事件中包含指针位置与按钮。 */
    Derived& onContextMenu(std::function<void(const PointerEvent&, const Rect&)> callback) {
        this->element_->interactive = true;
        this->element_->cursor = CursorShape::Hand;
        this->element_->onContextMenu = std::move(callback);
        return this->self();
    }

};

/** @brief Row、Column、Stack 与 Flow 的布局属性构建器。 */
class LayoutBuilder : public BuilderBase<LayoutBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    LayoutBuilder(Ui& ui, Element* element) : BuilderBase<LayoutBuilder>(ui, element) {}
    /** @brief 顶层布局的持久内容。读取的 Signal 更新时仅重建本布局的子节点。 */
    LayoutBuilder& reactiveContent(std::function<void(Ui&)> compose);
};

/** @brief 控制子内容是否组合，以及隐藏时保留还是销毁作用域状态。 */
class LoaderBuilder {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    LoaderBuilder(Ui& ui, std::string id);

    /** @brief 控制是否组合子内容；隐藏时状态保留或销毁由 mode 决定。 */
    LoaderBuilder& active(bool value = true) {
        active_ = value;
        return *this;
    }

    /** @brief 选择当前对象的运行或显示模式。 */
    LoaderBuilder& mode(LoaderMode value) {
        mode_ = value;
        return *this;
    }

    /** @brief 隐藏时不组合子内容，并释放该 loader 作用域的实例状态。 */
    LoaderBuilder& destroyOnHide() {
        mode_ = LoaderMode::DestroyOnHide;
        return *this;
    }

    /** @brief 隐藏时跳过子内容组合，但保留 loader 实例状态以供再次显示。 */
    LoaderBuilder& keepAlive() {
        mode_ = LoaderMode::KeepAlive;
        return *this;
    }

    /** @brief 注册子内容组合函数；捕获的引用须在函数执行时仍有效。 */
    template <typename Fn>
    LoaderBuilder& content(Fn&& compose);

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {}

private:
    Ui* ui_ = nullptr;
    std::string id_;
    bool active_ = true;
    LoaderMode mode_ = LoaderMode::DestroyOnHide;
};

/** @brief 矩形图元构建器，支持渐变、边框、阴影与圆角。 */
class RectBuilder : public ShapeBuilderBase<RectBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    RectBuilder(Ui& ui, Element* element) : ShapeBuilderBase<RectBuilder>(ui, element) {}
};

/** @brief 声明 Shadertoy pass graph 的绘制区域和播放控制。 */
class ShadertoyBuilder : public ShapeBuilderBase<ShadertoyBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    ShadertoyBuilder(Ui& ui, Element* element) : ShapeBuilderBase<ShadertoyBuilder>(ui, element) {}

    /** @brief 设置 Shadertoy pass graph；渲染时校验并创建对应资源。 */
    ShadertoyBuilder& graph(core::render::ShaderToyGraph value) {
        element_->shaderToyGraph = std::move(value);
        return *this;
    }

    /** @brief 设置 Shadertoy 离屏分辨率相对布局尺寸的缩放。 */
    ShadertoyBuilder& resolutionScale(float value) {
        element_->shaderToyResolutionScale = std::clamp(value, 0.125f, 4.0f);
        return *this;
    }

    /** @brief 设置 Shadertoy 时间推进倍率。 */
    ShadertoyBuilder& timeScale(float value) {
        element_->shaderToyTimeScale = std::max(0.0f, value);
        return *this;
    }

    /** @brief 暂停 Shadertoy 时间推进，不丢弃当前图像。 */
    ShadertoyBuilder& paused(bool value = true) {
        element_->shaderToyPaused = value;
        return *this;
    }

    /** @brief 更新 Shadertoy 重置键；值变化时重新初始化累计状态。 */
    ShadertoyBuilder& resetKey(std::uint64_t value) {
        element_->shaderToyResetKey = value;
        return *this;
    }

    /** @brief 接收 Shadertoy 校验、编译及资源错误。 */
    ShadertoyBuilder& onCompileError(std::function<void(const core::render::ShaderToyError&)> callback) {
        element_->onShaderToyError = std::move(callback);
        return *this;
    }
};

/** @brief 多边形与折线图元构建器；点坐标位于图元局部空间。 */
class PolygonBuilder : public ShapeBuilderBase<PolygonBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    PolygonBuilder(Ui& ui, Element* element) : ShapeBuilderBase<PolygonBuilder>(ui, element) {}

    /** @brief 替换图元的局部点列；不移动图元的布局位置。 */
    PolygonBuilder& points(std::vector<Vec2> value) {
        element_->polygonPoints = std::move(value);
        return *this;
    }

    /** @brief 在图元局部点列末尾添加一个点。 */
    PolygonBuilder& point(float x, float y) {
        element_->polygonPoints.push_back({x, y});
        return *this;
    }

    /** @brief 清空当前图元的局部点列。 */
    PolygonBuilder& clearPoints() {
        element_->polygonPoints.clear();
        return *this;
    }
    /** @brief 正值以折线描边绘制点列；NaN 点断开路径，0 恢复填充多边形。 */
    PolygonBuilder& strokeWidth(float value) { element_->strokeWidth = std::max(0.0f, value); return *this; }
};

/** @brief 文本图元构建器；排版宽度、换行、行数限制与溢出策略独立设置。 */
class TextBuilder : public BuilderBase<TextBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    TextBuilder(Ui& ui, Element* element) : BuilderBase<TextBuilder>(ui, element) {}

    /** @brief 设置 UTF-8 显示文本；超出布局框时按文本 overflow 策略处理。 */
    TextBuilder& text(const std::string& value) {
        element_->text = value;
        return *this;
    }

    /** @brief 设置字体族或字体文件；无法加载时按字体栈回退。 */
    TextBuilder& fontFamily(const std::string& value) {
        element_->fontFamily = value;
        return *this;
    }

    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    TextBuilder& fontSize(float value) {
        element_->fontSize = std::max(1.0f, value);
        return *this;
    }

    /** @brief 设置字体粗细请求，常用 400 为正常、700 为粗体。 */
    TextBuilder& fontWeight(int value) {
        element_->fontWeight = value;
        return *this;
    }

    /** @brief 指定当前图元颜色；分量使用 0..1 的 RGBA。 */
    TextBuilder& color(const Color& value) {
        element_->textColor = value;
        return *this;
    }

    /** @brief 设置不透明度；0 为透明，1 为完全不透明。 */
    TextBuilder& opacity(float value) {
        element_->opacity = std::clamp(value, 0.0f, 1.0f);
        return *this;
    }

    /** @brief 限制文本排版宽度；换行需启用 wrap，裁剪由 overflow 控制。 */
    TextBuilder& maxWidth(float value) {
        element_->maxWidth = std::max(0.0f, value);
        return *this;
    }

    /** @brief 允许按排版宽度换行；关闭时仍保留原文中的显式换行。 */
    TextBuilder& wrap(bool value = true) {
        element_->wrap = value;
        return *this;
    }

    /** @brief 设置文本溢出策略；不改变原始字符串与通用 clip 设置。 */
    TextBuilder& overflow(core::overflow value) {
        element_->overflow = value;
        return *this;
    }

    /** @brief 限制显示行数；0 表示不限行，换行仍由 wrap 控制。 */
    TextBuilder& maxLines(int value) {
        element_->maxLines = std::max(0, value);
        return *this;
    }

    /** @brief 设置文字相对布局框的水平对齐，不改变布局宽度。 */
    TextBuilder& horizontalAlign(HorizontalAlign value) {
        element_->horizontalAlign = value;
        return *this;
    }

    /** @brief 设置文字相对布局框的垂直对齐，不改变布局高度。 */
    TextBuilder& verticalAlign(VerticalAlign value) {
        element_->verticalAlign = value;
        return *this;
    }

    /** @brief 指定每行逻辑高度；0 使用字号推导的默认行高。 */
    TextBuilder& lineHeight(float value) {
        element_->lineHeight = std::max(0.0f, value);
        return *this;
    }

    /** @brief 用 Unicode 码点设置图标，并使用已配置的图标字体。 */
    TextBuilder& icon(unsigned int codepoint) {
        element_->text = utf8(codepoint);
        element_->fontFamily = "Icon";
        return *this;
    }

    /** @brief 用 UTF-8 字符串设置图标字形，并使用已配置的图标字体。 */
    TextBuilder& icon(const std::string& value) {
        element_->text = value;
        element_->fontFamily = "Icon";
        return *this;
    }

};

/** @brief 图片图元构建器；可选择普通来源、动态像素流或外部 GPU 图像。 */
class ImageBuilder : public BuilderBase<ImageBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    ImageBuilder(Ui& ui, Element* element) : BuilderBase<ImageBuilder>(ui, element) {}

    /** @brief 指定图片或 SVG 来源；支持情况由图元类型决定。 */
    ImageBuilder& source(const std::string& value) {
        // 继承的链式 setter 返回 ImageBuilder&，源语义必须由元素类型决定。
        if (element_->kind == ElementKind::Svg) {
            element_->svgSource = value;
            element_->imageSource.clear();
        } else {
            element_->imageSource = value;
            element_->svgSource.clear();
        }
        element_->imageStream.reset();
        element_->gpuImage.reset();
        return *this;
    }

    /** @brief 绑定共享图像流；覆盖普通文件来源。 */
    ImageBuilder& stream(const std::shared_ptr<core::render::ImageStream>& value) {
        element_->gpuImage.reset();
        element_->imageStream = value;
        element_->imageSource.clear();
        element_->svgSource.clear();
        return *this;
    }

    /** @brief 绑定外部 GPU 图像；原纹理内容变化后递增 revision 并请求 UI 更新。 */
    ImageBuilder& texture(const std::shared_ptr<const core::render::GpuImage>& value,
                          std::uint64_t revision = 0) {
        element_->gpuImage = value;
        element_->gpuImageRevision = revision;
        element_->imageStream.reset();
        element_->imageSource.clear();
        element_->svgSource.clear();
        return *this;
    }

    /** @brief 使用 Bing 每日图片接口生成远程图片来源。 */
    ImageBuilder& bingDaily(int idx = 0, const std::string& mkt = "zh-CN") {
        return source("bing://daily?idx=" + std::to_string(std::max(0, idx)) + "&mkt=" + mkt);
    }

    /** @brief 设置与图像像素相乘的 RGBA 调色值。 */
    ImageBuilder& tint(const Color& value) {
        element_->color = value;
        return *this;
    }

    /** @brief 设置圆角的逻辑半径。 */
    ImageBuilder& radius(float value) {
        element_->radius = std::max(0.0f, value);
        return *this;
    }

    /** @brief 设置不透明度；0 为透明，1 为完全不透明。 */
    ImageBuilder& opacity(float value) {
        element_->opacity = std::clamp(value, 0.0f, 1.0f);
        return *this;
    }

    /** @brief 设置模糊半径；使用逻辑单位。 */
    ImageBuilder& blur(float value) {
        element_->blur = std::max(0.0f, value);
        return *this;
    }

    /** @brief 切换图像纹理的纵向翻转。 */
    ImageBuilder& flipVertically(bool value = true) {
        element_->imageFlipVertically = value;
        return *this;
    }

    /** @brief 选择图像在布局框内的缩放与裁剪策略。 */
    ImageBuilder& fit(ImageFit value) {
        element_->imageFit = value;
        return *this;
    }

    /** @brief 保持图片纵横比铺满区域，超出部分裁剪。 */
    ImageBuilder& cover() {
        return fit(ImageFit::Cover);
    }

    /** @brief 保持图片纵横比完整显示，剩余空间留空。 */
    ImageBuilder& contain() {
        return fit(ImageFit::Contain);
    }

    /** @brief 把图像拉伸到布局宽高，不保持纵横比。 */
    ImageBuilder& stretch() {
        return fit(ImageFit::Stretch);
    }

    /** @brief 指定 cover 裁剪所使用的逻辑视口尺寸与偏移。 */
    ImageBuilder& coverViewport(float canvasWidth, float canvasHeight, float offsetX = 0.0f, float offsetY = 0.0f) {
        element_->imageHasCoverViewport = true;
        element_->imageCoverViewportSize = {std::max(0.0f, canvasWidth), std::max(0.0f, canvasHeight)};
        element_->imageCoverViewportOffset = {std::max(0.0f, offsetX), std::max(0.0f, offsetY)};
        return *this;
    }

    /** @brief 设置视觉平移，不改变父布局分配的空间。 */
    ImageBuilder& translate(float xValue, float yValue) {
        element_->transform.translate = {xValue, yValue};
        return *this;
    }

    /** @brief 设置三维视觉平移，不改变布局尺寸。 */
    ImageBuilder& translate3d(float xValue, float yValue, float zValue) {
        element_->transform.translate = {xValue, yValue};
        element_->transform.translateZ = zValue;
        return *this;
    }

    /** @brief 设置横向视觉平移，不重新排列兄弟节点。 */
    ImageBuilder& translateX(float value) {
        element_->transform.translate.x = value;
        return *this;
    }

    /** @brief 设置纵向视觉平移，不重新排列兄弟节点。 */
    ImageBuilder& translateY(float value) {
        element_->transform.translate.y = value;
        return *this;
    }

    /** @brief 设置深度方向视觉平移；配合透视变换使用。 */
    ImageBuilder& translateZ(float value) {
        element_->transform.translateZ = value;
        return *this;
    }

    /** @brief 设置缩放系数；1 表示原尺寸。 */
    ImageBuilder& scale(float value) {
        element_->transform.scale = {value, value};
        return *this;
    }

    /** @brief 设置缩放系数；1 表示原尺寸。 */
    ImageBuilder& scale(float xValue, float yValue) {
        element_->transform.scale = {xValue, yValue};
        return *this;
    }

    /** @brief 设置平面视觉旋转，角度使用弧度。 */
    ImageBuilder& rotate(float radians) {
        element_->transform.rotate = radians;
        return *this;
    }

    /** @brief 设置绕 X 轴的视觉旋转，使用弧度。 */
    ImageBuilder& rotateX(float radians) {
        element_->transform.rotateX = radians;
        return *this;
    }

    /** @brief 设置绕 Y 轴的视觉旋转，使用弧度。 */
    ImageBuilder& rotateY(float radians) {
        element_->transform.rotateY = radians;
        return *this;
    }

    /** @brief 设置绕 Z 轴的视觉旋转，使用弧度。 */
    ImageBuilder& rotateZ(float radians) {
        element_->transform.rotate = radians;
        return *this;
    }

    /** @brief 设置透视距离，配合三维视觉变换使用。 */
    ImageBuilder& perspective(float value) {
        element_->transform.perspective = std::max(0.0f, value);
        return *this;
    }

    /** @brief 设置变换原点相对布局框的比例坐标。 */
    ImageBuilder& transformOrigin(float xValue, float yValue) {
        element_->transform.origin = {xValue, yValue};
        return *this;
    }
};

/** @brief SVG 图元构建器；解析后的图像复用图片布局与交互属性。 */
class SvgBuilder : public ImageBuilder {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    SvgBuilder(Ui& ui, Element* element) : ImageBuilder(ui, element) {}

    /** @brief 指定图片或 SVG 来源；支持情况由图元类型决定。 */
    SvgBuilder& source(std::string value) {
        ImageBuilder::source(value);
        return *this;
    }

};

/** @brief 调试器选中的布局节点。屏幕位置和尺寸均为逻辑单位。 */
struct LayoutSelection {
    std::string id;
    Rect bounds;
    EdgeInsets margin, padding;
    ElementKind kind{};
    bool disabled = false;
};

/** @brief 每个 Runtime 的声明式界面构建上下文；begin/end 组织一次组合，稳定 id 用于跨帧状态复用。 */
class Ui {
public:
    detail::ComponentBuild componentBuild() const { return detail::ComponentBuild(frame_); }
    /** @brief 为已配置 layoutInspector(true) 的窗口提供本次组合的源码查询函数。此调用不会开启检查器。 */
    void enableLayoutInspector(std::function<std::string(const std::string&)> source = {},
                               std::function<std::string(const std::string&)> starterForSource = {}) {
        if (!inspector_.enabled) return;
        inspector_.source = std::move(source);
        inspector_.starterForSource = std::move(starterForSource);
    }
    /** @brief 在按钮事件中打开检查器。窗口未配置 layoutInspector(true) 时无效。 */
    void openLayoutInspector() { if (inspector_.enabled) inspector_.active = true; }
    bool layoutInspectorOpen() const { return inspector_.active; }
    const LayoutSelection* inspectedElement() const { return inspector_.selected(); }
    void markComponent(const std::string& id) {
        if (inspector_.enabled) inspector_.boundaries[resolveId(id)] = Inspector::Boundary::Component;
    }
    /** @brief 构建容器接受的自定义内容，允许检查器单独选取回调中声明的节点。 */
    template<class Fn, class... Args>
    void componentContent(Fn&& compose, Args&&... args) {
        if (!inspector_.enabled) {
            std::forward<Fn>(compose)(std::forward<Args>(args)...);
            return;
        }
        auto& children = stack_.empty() ? roots_ : stack_.back()->children;
        const auto first = children.size();
        std::forward<Fn>(compose)(std::forward<Args>(args)...);
        // A nested component already owns its implementation nodes. Keep its marker.
        for (auto i = first; i < children.size(); ++i)
            inspector_.boundaries.try_emplace(children[i]->id, Inspector::Boundary::Content);
    }
    /** @brief 开始一次指定页面的 UI 声明；同一页面的 id 在帧间保持稳定。 */
    void begin(const std::string& pageId = "") {
        if (inspector_.enabled) {
            inspector_.boundaries.clear();
            inspector_.source = {};
            inspector_.starterForSource = {};
        }
        frame_ = std::make_shared<int>(0);
        reactiveRoots_.clear();
        pageId_ = pageId;
        scopeStack_.clear();
        rebuildIdPrefix();
        if (recycled_) recycled_->collect(roots_);
        else roots_.clear();
        orderedRoots_.clear();
        hasDependentVisuals_ = false;
        hasBackdropBlur_ = false;
        stack_.clear();
        pendingRoot_ = {};
        if (recycled_) {
            // Existing keys are storage only until the new declaration claims
            // them. find() must never return an element from the old tree.
            for (auto& entry : index_) entry.second = nullptr;
            recycled_->unclaimed = index_.size();
        } else {
            index_.clear();
        }
        generatedFocusRingOwner_.clear();
        generatedId_ = 0;
    }

    /** @brief 结束本次 UI 声明并完成作用域收尾。 */
    void end() {
        frame_.reset();
        stack_.clear();
        if (!generatedFocusRingOwner_.empty()) {
            const auto ringId = generatedFocusRingOwner_ + ".focusRing";
            if (auto* owner = find(generatedFocusRingOwner_)) {
                auto& children = owner->children;
                children.erase(std::remove_if(children.begin(), children.end(), [&](const auto& child) {
                    return child->id == ringId;
                }), children.end());
            }
            index_.erase(ringId);
            generatedFocusRingOwner_.clear();
        }
        // 焦点框复用现有 Rect 渲染与 dirty/layer 失效路径，不增加后端特判。
        Element* focused = find(focusedId_);
        if (focusVisible_ && focused && focused->focusable && !focused->disabled) {
            auto ring = std::make_unique<Element>();
            ring->kind = ElementKind::Rect;
            ring->id = focusedId_ + ".focusRing";
            ring->width = SizeValue::fill();
            ring->height = SizeValue::fill();
            ring->ignoreLayout = true;
            ring->color = {0, 0, 0, 0};
            ring->border = {2.0f, Color{0.25f, 0.6f, 1.0f, 1.0f}};
            ring->radius = focused->radius;
            ring->accessibleHidden = true;
            // A custom focus ring with this id takes precedence.
            if (!index_.emplace(ring->id, ring.get()).second) return;
            focused->children.push_back(std::move(ring));
            generatedFocusRingOwner_ = focusedId_;
        }
    }

    /** @brief 返回当前布局的语义树；隐藏和全透明子树不会导出。 */
    std::vector<AccessibleNode> accessibilityTree() const {
        std::vector<AccessibleNode> result;
        const auto visit = [&](const auto& self, const Element& element, const std::string& parent, bool disabled) -> void {
            if (element.accessibleHidden || element.opacity <= 0.0f) return;
            disabled = disabled || element.disabled;
            std::string owner = parent;
            if (element.accessibleRole != AccessibleRole::None) {
                AccessibleNode node;
                node.id = element.id;
                node.parentId = parent;
                node.role = element.accessibleRole;
                node.name = element.accessibleName;
                if (node.name.empty()) {
                    const auto label = [&](const auto& self, const Element& item) -> std::string {
                        if (item.kind == ElementKind::Text) return item.text;
                        for (const auto& child : item.children) {
                            auto text = self(self, *child);
                            if (!text.empty()) return text;
                        }
                        return {};
                    };
                    node.name = label(label, element);
                }
                node.value = element.accessibleValue;
                node.bounds = {element.frame.x, element.frame.y, element.frame.width, element.frame.height};
                node.disabled = disabled;
                node.checked = element.accessibleChecked;
                node.selected = element.accessibleSelected;
                node.expanded = element.accessibleExpanded;
                node.focused = element.id == focusedId_;
                result.push_back(std::move(node));
                owner = element.id;
            }
            for (const auto& child : element.children) self(self, *child, owner, disabled);
        };
        for (const auto& root : roots_) visit(visit, *root, {}, false);
        return result;
    }

    /** @brief 创建横向布局构建器；id 在页面作用域内唯一且稳定。 */
    LayoutBuilder row(const std::string& id = "") {
        return LayoutBuilder(*this, addElement(ElementKind::Row, id));
    }

    /** @brief 创建纵向布局构建器；id 在页面作用域内唯一且稳定。 */
    LayoutBuilder column(const std::string& id = "") {
        return LayoutBuilder(*this, addElement(ElementKind::Column, id));
    }

    /** @brief 创建放不下时自动换行的流式布局构建器。 */
    LayoutBuilder flow(const std::string& id = "") {
        return LayoutBuilder(*this, addElement(ElementKind::Flow, id));
    }

    /** @brief 创建叠放布局构建器，支持显式定位和对齐。 */
    LayoutBuilder stack(const std::string& id = "") {
        return LayoutBuilder(*this, addElement(ElementKind::Stack, id));
    }

    /** @brief 创建具有独立状态作用域的条件组合容器。 */
    LoaderBuilder loader(const std::string& id) {
        return LoaderBuilder(*this, id);
    }

    /** @brief 创建矩形图元构建器，不自动获得交互能力。 */
    RectBuilder rect(const std::string& id) {
        return RectBuilder(*this, addElement(ElementKind::Rect, id));
    }

    /** @brief 创建 Shadertoy 绘制图元构建器。 */
    ShadertoyBuilder shadertoy(const std::string& id) {
        return ShadertoyBuilder(*this, addElement(ElementKind::Shadertoy, id));
    }

    /** @brief 创建多边形或折线图元构建器。 */
    PolygonBuilder polygon(const std::string& id) {
        return PolygonBuilder(*this, addElement(ElementKind::Polygon, id));
    }

    /** @brief 创建文本图元构建器；id 需在作用域内唯一且跨帧稳定。 */
    TextBuilder text(const std::string& id) {
        return TextBuilder(*this, addElement(ElementKind::Text, id));
    }

    /** @brief 创建图片图元构建器；id 需在作用域内唯一且跨帧稳定。 */
    ImageBuilder image(const std::string& id) {
        return ImageBuilder(*this, addElement(ElementKind::Image, id));
    }

    /** @brief 创建 SVG 图元构建器，来源由 source 指定。 */
    SvgBuilder svg(const std::string& id) {
        return SvgBuilder(*this, addElement(ElementKind::Svg, id));
    }

    /** @brief 按给定逻辑宽高完成测量与定位，更新元素的 frame。 */
    void layout(float width, float height) {
        layoutRoots(width, height, nullptr);
    }

private:
    void layoutRoots(float width, float height, Element* changed) {
        for (const auto& root : roots_) {
            if (changed && root.get() != changed) continue;
            const bool fixedStack = root->kind == ElementKind::Stack && plainFixed(*root);
            if (fixedStack && layoutFixedStack(*root)) continue;
            std::vector<std::pair<Element*, Node*>> links;
            std::unique_ptr<Node> layoutRoot = buildLayoutNode(*root, links, fixedStack);
            layoutRoot->measure(width, height);
            layoutRoot->layout(root->hasX ? root->x : 0.0f, root->hasY ? root->y : 0.0f);
            for (const auto& link : links) {
                link.first->frame = link.second->frame();
            }
        }
        rebuildOrderedElements(changed);
    }

public:
    /** @brief 测量已声明的子树，不重复执行声明回调或改变最终布局。 */
    float measureHeight(const std::string& id, float width) {
        auto* element = find(id);
        if (!element) return 0;
        std::vector<std::pair<Element*, Node*>> links;
        auto node = buildLayoutNode(*element, links);
        node->measure(width, 0);
        node->layout(0, 0);
        return node->frame().height;
    }

    /** @brief 按给定逻辑宽高完成测量与定位，更新元素的 frame。 */
    void layout(const Screen& screen) {
        layout(screen.width, screen.height);
    }

    /** @brief 按完整或当前作用域 id 查找元素；找不到返回 nullptr，指针不跨重组保存。 */
    Element* find(const std::string& id) {
        return const_cast<Element*>(std::as_const(*this).find(id));
    }

    /** @brief 按完整或当前作用域 id 查找元素；找不到返回 nullptr，指针不跨重组保存。 */
    const Element* find(const std::string& id) const {
        // Most runtime lookups already have a fully qualified ID.
        const auto it = qualified(id) ? index_.find(id) : index_.find(resolveId(id));
        return it == index_.end() ? nullptr : it->second;
    }

    /** @brief 借用本次声明的根节点集合，所有权保留在 Ui。 */
    const std::vector<std::unique_ptr<Element>>& roots() const {
        return roots_;
    }

    /** @brief 借用按绘制层级排序的根节点列表；重组或重新布局后可能失效。 */
    const std::vector<const Element*>& orderedRoots() const {
        return orderedRoots_;
    }

    /** @brief 查询当前 UI 树是否存在依赖其他节点的视觉状态。 */
    bool hasDependentVisuals() const {
        return hasDependentVisuals_;
    }

    /** @brief 查询当前 UI 树是否包含背景模糊依赖。 */
    bool hasBackdropBlur() const {
        return hasBackdropBlur_;
    }

    /** @brief 查询节点或其内部控件当前是否拥有键盘焦点。 */
    bool isFocused(const std::string& id) const {
        if (focusedId_.empty()) return false;
        if (focusedId_ == resolveId(id)) return true;
        const Element* root = find(id);
        return root && containsFocus(*root);
    }

    /** @brief 为可复用内容限定节点和状态的 id 前缀，不创建额外布局节点。 */
    template <typename Fn>
    void scope(const std::string& id, Fn&& compose) {
        ScopeRestore restore{*this};
        pushScope(id);
        std::forward<Fn>(compose)();
    }

    /** @brief 取得页面和 loader 作用域内按 id 保存的 T 状态；T 必须可默认构造。 */
    template <typename T>
    T& state(const std::string& id) {
        return stateStore_.get<T>(resolveId(id));
    }

    /** @brief 按作用域前缀销毁实例状态；之前取得的引用随之失效。 */
    void releaseStateScope(const std::string& id) {
        const std::string scope = resolveId(id);
        stateStore_.releasePrefix(scope);
        releasedStateScopes_.push_back(scope);
    }

    /** @brief 在下次 compose 后请求焦点；目标必须可见、可聚焦且位于活动焦点范围内。 */
    void requestFocus(const std::string& id) { focusRequest_ = resolveId(id); }

    /** @brief 在输入回调中声明本次变化只影响一个顶层容器。输入分发结束后重建它的子节点。 */
    void requestRootUpdate(const std::string& id, std::function<void(Ui&, const Screen&)> children) {
        const auto target = resolveId(id);
        if ((!pendingRoot_.id.empty() && pendingRoot_.id != target) || target.empty())
            pendingRoot_.conflict = true;
        pendingRoot_.id = target;
        pendingRoot_.children = std::move(children);
    }

    /** @brief 销毁当前 Ui 持有的全部实例状态。 */
    void clearState() {
        pendingRoot_ = {};
        stateStore_.clear();
        releasedStateScopes_.clear();
        focusRequest_.clear();
    }

private:
    friend class Runtime;
    friend class LayoutBuilder;
    friend class LoaderBuilder;
    friend class BuilderBase<LayoutBuilder>;
    friend class BuilderBase<RectBuilder>;
    friend class BuilderBase<ShadertoyBuilder>;
    friend class BuilderBase<PolygonBuilder>;
    friend class BuilderBase<TextBuilder>;
    friend class BuilderBase<ImageBuilder>;

    bool containsFocus(const Element& element) const {
        if (element.id == focusedId_) return true;
        for (const auto& child : element.children)
            if (containsFocus(*child)) return true;
        return false;
    }

    void setFocusedId(const std::string& id) {
        focusedId_ = id;
    }

    void setFocusVisible(bool visible) {
        focusVisible_ = visible;
    }

    std::vector<std::string> consumeReleasedStateScopes() {
        std::vector<std::string> scopes = std::move(releasedStateScopes_);
        releasedStateScopes_.clear();
        return scopes;
    }

    // Keep only raw storage during one full composition. Callbacks and resource
    // owners are destroyed before composing, and unused blocks are returned at
    // the end of the call, including on exceptions. No process-wide pool.
    struct ElementStorage {
        static_assert(alignof(Element) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__);
        struct Release {
            void operator()(void* block) const noexcept { ::operator delete(block); }
        };
        std::vector<std::unique_ptr<void, Release>> blocks;
        std::size_t unclaimed = 0;

        void collect(std::vector<std::unique_ptr<Element>>& nodes) {
            for (auto& node : nodes) {
                if (!node->children.empty()) {
                    // This callback follows children in Element, so ordinary
                    // destruction releases its captures before the children.
                    node->onOutsidePress = nullptr;
                    collect(node->children);
                }
                std::unique_ptr<void, Release> block(node.release());
                static_cast<Element*>(block.get())->~Element();
                blocks.push_back(std::move(block));
            }
            nodes.clear();
        }
        std::unique_ptr<Element> take() {
            // Leave the block on the list if construction throws.
            auto* element = ::new (blocks.back().get()) Element();
            blocks.back().release();
            blocks.pop_back();
            return std::unique_ptr<Element>(element);
        }
    };

    void finishRecycling() {
        if (recycled_ && recycled_->unclaimed) {
            for (auto it = index_.begin(); it != index_.end();) {
                if (!it->second) it = index_.erase(it);
                else ++it;
            }
        }
        recycled_.reset();
    }

    Element* addElement(ElementKind kind, const std::string& id) {
        auto element = recycled_ && !recycled_->blocks.empty() ? recycled_->take() : std::make_unique<Element>();
        element->kind = kind;
        element->id = id.empty() ? makeGeneratedId(kind) : resolveId(id);
        Element* raw = element.get();
        const auto entry = index_.try_emplace(raw->id, raw);
        if (!entry.second) {
            if (entry.first->second)
                throw std::invalid_argument("EUI: duplicate element id '" + raw->id + "'. Use ui.scope() or a unique id.");
            entry.first->second = raw;
            --recycled_->unclaimed;
        }

        if (stack_.empty()) {
            roots_.push_back(std::move(element));
        } else {
            stack_.back()->children.push_back(std::move(element));
        }

        return raw;
    }

    void push(Element* element) {
        stack_.push_back(element);
    }

    void pop() {
        if (!stack_.empty()) {
            stack_.pop_back();
        }
    }

    struct ScopeRestore {
        Ui& ui;
        const std::size_t depth = ui.scopeStack_.size();
        const std::size_t length = ui.idPrefix_.size();
        ~ScopeRestore() {
            ui.scopeStack_.resize(depth);
            ui.idPrefix_.resize(length);
        }
    };

    void pushScope(const std::string& id) {
        const std::string scope = normalizeScopeId(id);
        if (!scope.empty()) {
            scopeStack_.push_back(scope);
            idPrefix_.append(scope).push_back('.');
        }
    }

    void rebuildIdPrefix() {
        idPrefix_ = pageId_;
        if (!idPrefix_.empty()) idPrefix_.push_back('.');
        for (const auto& scope : scopeStack_) idPrefix_.append(scope).push_back('.');
    }

    bool qualified(const std::string& id) const {
        return id.empty() || idPrefix_.empty() || id.compare(0, idPrefix_.size(), idPrefix_) == 0;
    }

    std::string resolveId(const std::string& id) const {
        if (qualified(id)) return id;
        return idPrefix_ + id;
    }

    std::string normalizeScopeId(const std::string& id) const {
        if (id.empty()) {
            return {};
        }
        const std::string pagePrefix = pageId_.empty() ? std::string{} : pageId_ + ".";
        std::string scope = id;
        if (!pagePrefix.empty() && scope.rfind(pagePrefix, 0) == 0) {
            scope = scope.substr(pagePrefix.size());
        }
        for (const std::string& parent : scopeStack_) {
            const std::string parentPrefix = parent + ".";
            if (scope.rfind(parentPrefix, 0) == 0) {
                scope = scope.substr(parentPrefix.size());
            }
        }
        return scope;
    }

    std::string makeGeneratedId(ElementKind kind) {
        const char* prefix = "__stack";
        if (kind == ElementKind::Row) {
            prefix = "__row";
        } else if (kind == ElementKind::Column) {
            prefix = "__column";
        } else if (kind == ElementKind::Rect) {
            prefix = "__rect";
        } else if (kind == ElementKind::Shadertoy) {
            prefix = "__shadertoy";
        } else if (kind == ElementKind::Polygon) {
            prefix = "__polygon";
        } else if (kind == ElementKind::Text) {
            prefix = "__text";
        } else if (kind == ElementKind::Image) {
            prefix = "__image";
        } else if (kind == ElementKind::Svg) {
            prefix = "__svg";
        }
        std::string id;
        do {
            id = resolveId(std::string(prefix) + "." + std::to_string(generatedId_++));
        } while (find(id));
        return id;
    }

    static bool plainFixed(const Element& e) {
        return e.width.mode == SizeMode::Fixed && e.height.mode == SizeMode::Fixed && e.minLayoutWidth == 0 &&
               e.minLayoutHeight == 0 && e.maxLayoutWidth == 0 && e.maxLayoutHeight == 0 && e.padding.left == 0 &&
               e.padding.right == 0 && e.padding.top == 0 && e.padding.bottom == 0 && e.margin.left == 0 &&
               e.margin.right == 0 && e.margin.top == 0 && e.margin.bottom == 0 && e.flexGrow == 0 &&
               e.flexShrink == 0 && !e.ignoreLayout;
    }

    static bool positionedLeaf(const Element& e) {
        return e.hasX && e.hasY && e.children.empty() && plainFixed(e);
    }

    static bool layoutFixedStack(Element &element) {
        // A fixed stack's size and sibling positions cannot depend on these
        // leaves. Only send the remaining subtrees through Node measurement.
        element.frame = {element.hasX ? element.x : 0, element.hasY ? element.y : 0, std::max(0.f, element.width.value),
                         std::max(0.f, element.height.value)};
        bool complete = true;
        for (const auto &child : element.children) {
            if (!positionedLeaf(*child)) {
                complete = false;
                continue;
            }
            child->frame = {element.frame.x + child->x, element.frame.y + child->y, std::max(0.f, child->width.value),
                            std::max(0.f, child->height.value)};
        }
        return complete;
    }

    static std::unique_ptr<Node> buildLayoutNode(Element& element, std::vector<std::pair<Element*, Node*>>& links,
                                                bool skipPositionedLeaves = false) {
        auto node = std::make_unique<Node>(element.layoutType());
        node->setWidth(element.width);
        node->setHeight(element.height);
        node->setMargin(element.margin);
        node->setPadding(element.padding);
        node->setPosition(element.x, element.y, element.hasX, element.hasY);
        node->setSpacing(element.spacing);
        node->setLineSpacing(element.lineSpacing);
        node->setMainAlign(element.mainAlign);
        node->setCrossAlign(element.crossAlign);
        node->setMinWidth(element.minLayoutWidth);
        node->setMinHeight(element.minLayoutHeight);
        node->setMaxWidth(element.maxLayoutWidth);
        node->setMaxHeight(element.maxLayoutHeight);
        node->setFlexGrow(element.flexGrow);
        node->setFlexShrink(element.flexShrink);
        node->setIgnoreLayout(element.ignoreLayout);
        if (element.kind == ElementKind::Text &&
            (element.width.mode != SizeMode::Fixed || element.height.mode != SizeMode::Fixed)) {
            TextStyle style;
            style.text = element.text;
            style.fontFamily = element.fontFamily;
            style.fontSize = element.fontSize;
            style.fontWeight = element.fontWeight;
            style.maxWidth = element.maxWidth;
            style.wrap = element.wrap;
            style.lineHeight = element.lineHeight;
            style.overflow = element.overflow;
            style.maxLines = element.maxLines;
            node->setMeasureFunction([style = std::move(style)](float width, float) mutable {
                if (style.wrap || style.overflow != core::overflow::Visible) {
                    TextStyle constrained = style;
                    if (width > 0.0f) {
                        constrained.maxWidth = style.maxWidth > 0.0f ? std::min(width, style.maxWidth) : width;
                    }
                    const Vec2 size = TextPrimitive::measureTextSize(constrained);
                    return LayoutRect{0.0f, 0.0f, size.x, size.y};
                }
                const Vec2 size = TextPrimitive::measureTextSize(style);
                return LayoutRect{0.0f, 0.0f, size.x, size.y};
            });
        }

        Node* raw = node.get();
        links.push_back({&element, raw});
        for (auto& child : element.children) {
            if (skipPositionedLeaves && positionedLeaf(*child) &&
                std::isfinite(child->width.value) && std::isfinite(child->height.value)) continue;
            raw->addChild(buildLayoutNode(*child, links));
        }
        return node;
    }

    void rebuildOrderedElements(Element* changed) {
        orderedRoots_.clear();
        orderedRoots_.reserve(roots_.size());
        hasDependentVisuals_ = false;
        hasBackdropBlur_ = false;
        for (const auto& root : roots_) {
            root->parent = nullptr;
            orderedRoots_.push_back(root.get());
            if (!changed || root.get() == changed) rebuildOrderedChildren(*root);
            hasDependentVisuals_ = hasDependentVisuals_ || root->subtreeHasDependentVisuals;
            hasBackdropBlur_ = hasBackdropBlur_ || root->subtreeHasBackdropBlur;
        }
        sortByZ(orderedRoots_);
    }

    static void sortByZ(std::vector<const Element*>& nodes) {
        const auto less = [](const Element* a, const Element* b) {
            return a->subtreeMaxZIndex < b->subtreeMaxZIndex;
        };
        if (nodes.size() > 1 && !std::is_sorted(nodes.begin(), nodes.end(), less))
            std::stable_sort(nodes.begin(), nodes.end(), less);
    }

    static void rebuildOrderedChildren(Element& element) {
        element.childSpatialIndex.reset();
        element.retainedSignatureCache.valid = false;
        element.orderedChildren.clear();
        element.orderedChildren.reserve(element.children.size());
        element.subtreeNeedsUpdate = elementNeedsUpdate(element);
        element.subtreeHasBindings = !element.scrollStateId.empty() || !element.sliderStateId.empty();
        element.subtreeMaxZIndex = element.zIndex;
        element.subtreeHasDependentVisuals = elementHasDependentVisuals(element);
        element.subtreeHasBackdropBlur = elementHasBackdropBlur(element);
        element.subtreeBlocksRetainedLayer = elementBlocksRetainedLayer(element);
        element.subtreeHasText = element.kind == ElementKind::Text;
        element.subtreeHasImage = element.kind == ElementKind::Image || element.kind == ElementKind::Svg;
        for (const auto& child : element.children) {
            child->parent = &element;
            element.orderedChildren.push_back(child.get());
            rebuildOrderedChildren(*child);
            if (!element.stackingContext) {
                element.subtreeMaxZIndex = std::max(element.subtreeMaxZIndex, child->subtreeMaxZIndex);
            }
            element.subtreeNeedsUpdate = element.subtreeNeedsUpdate || child->subtreeNeedsUpdate;
            element.subtreeHasBindings = element.subtreeHasBindings || child->subtreeHasBindings;
            element.subtreeHasDependentVisuals = element.subtreeHasDependentVisuals || child->subtreeHasDependentVisuals;
            element.subtreeHasBackdropBlur = element.subtreeHasBackdropBlur || child->subtreeHasBackdropBlur;
            element.subtreeBlocksRetainedLayer = element.subtreeBlocksRetainedLayer || child->subtreeBlocksRetainedLayer;
            element.subtreeHasText = element.subtreeHasText || child->subtreeHasText;
            element.subtreeHasImage = element.subtreeHasImage || child->subtreeHasImage;
        }
        sortByZ(element.orderedChildren);
    }

    static bool elementNeedsUpdate(const Element& element) {
        return element.interactive ||
               element.focusable ||
               element.disabled ||
               element.hasImeRect ||
               element.onClick ||
               element.onPress ||
               element.onRelease ||
               element.onMove ||
               element.onContextMenu ||
               element.onHoverChanged ||
               element.onFocusChanged ||
               element.onTextInput ||
               element.onScroll ||
               element.onScrollOffsetChanged ||
               element.onPreciseScrollOffsetChanged ||
               element.onDrag ||
               element.onFileDrop ||
               element.onTimer ||
               element.onFrame ||
               element.timerSeconds > 0.0f ||
               element.transition.enabled ||
               !element.visualStateSourceId.empty() ||
               !element.hoverOpacitySourceId.empty() ||
               !element.pointerRuntimeSourceId.empty() ||
               !element.scrollStateId.empty() ||
               !element.scrollContentSourceId.empty() ||
               !element.scrollDragSourceId.empty() ||
               !element.scrollThumbSourceId.empty() ||
               !element.sliderStateId.empty() ||
               !element.sliderInputSourceId.empty() ||
               !element.sliderFillSourceId.empty() ||
               !element.sliderKnobSourceId.empty() ||
               !element.dirtyKey.empty() ||
               element.kind == ElementKind::Shadertoy ||
               (element.kind == ElementKind::Image &&
                (!element.imageSource.empty() || element.imageStream != nullptr || element.gpuImage != nullptr)) ||
               element.kind == ElementKind::Svg;
    }

    static bool elementHasDependentVisuals(const Element& element) {
        return !element.visualStateSourceId.empty() || !element.hoverOpacitySourceId.empty();
    }

    static bool elementHasBackdropBlur(const Element& element) {
        return element.kind == ElementKind::Rect &&
               (element.blur > 0.0f ||
                (element.transition.enabled && hasAnimProperty(element.transition.properties, AnimProperty::Blur)));
    }

    static bool elementBlocksRetainedLayer(const Element& element) {
        return element.clip ||
               (element.kind == ElementKind::Text && element.overflow != core::overflow::Visible) ||
               element.interactive ||
               element.focusable ||
               element.hasImeRect ||
               element.onClick ||
               element.onPress ||
               element.onRelease ||
               element.onMove ||
               element.onContextMenu ||
               element.onHoverChanged ||
               element.onFocusChanged ||
               element.onTextInput ||
               element.onScroll ||
               element.onScrollOffsetChanged ||
               element.onPreciseScrollOffsetChanged ||
               element.onDrag ||
               element.onFileDrop ||
               element.onTimer ||
               element.onFrame ||
               element.timerSeconds > 0.0f ||
               !element.visualStateSourceId.empty() ||
               !element.hoverOpacitySourceId.empty() ||
               !element.pointerRuntimeSourceId.empty() ||
               !element.scrollStateId.empty() ||
               !element.scrollContentSourceId.empty() ||
               !element.scrollDragSourceId.empty() ||
               !element.scrollThumbSourceId.empty() ||
               !element.sliderStateId.empty() ||
               !element.sliderInputSourceId.empty() ||
               !element.sliderFillSourceId.empty() ||
               !element.sliderKnobSourceId.empty() ||
               !element.dirtyKey.empty() ||
               element.kind == ElementKind::Shadertoy ||
               (element.kind == ElementKind::Image && element.imageStream != nullptr);
    }

    struct Inspector {
        bool enabled = false, active = false, locked = false;
        enum class Boundary { Component, Content };
        std::unordered_map<std::string, Boundary> boundaries;
        std::vector<LayoutSelection> path;
        std::size_t level = 0;
        std::string feedback, overlayId, snippet, starter;
        std::function<std::string(const std::string&)> source, starterForSource;
        const LayoutSelection* selected() const {
            return active && level < path.size() ? &path[level] : nullptr;
        }
    } inspector_;
    std::shared_ptr<int> frame_ = std::make_shared<int>(0);
    struct ReactiveRoot {
        std::function<void(Ui&)> compose;
        std::shared_ptr<eui::detail::SignalObserver> observer;
        std::vector<std::string> scopes;
    };
    std::unordered_map<std::string, ReactiveRoot> reactiveRoots_;
    std::string pageId_;
    std::string idPrefix_;
    std::vector<std::string> scopeStack_;
    std::vector<std::unique_ptr<Element>> roots_;
    std::optional<ElementStorage> recycled_;
    std::vector<const Element*> orderedRoots_;
    bool hasDependentVisuals_ = false;
    bool hasBackdropBlur_ = false;
    std::vector<Element*> stack_;
    std::unordered_map<std::string, Element*> index_;
    std::string focusedId_;
    bool focusVisible_ = false;
    StateStore stateStore_;
    std::vector<std::string> releasedStateScopes_;
    std::string focusRequest_;
    struct RootUpdate {
        std::string id;
        std::function<void(Ui&, const Screen&)> children;
        bool conflict = false;
    } pendingRoot_;
    std::string generatedFocusRingOwner_;
    std::size_t generatedId_ = 0;
};

inline LayoutBuilder& LayoutBuilder::reactiveContent(std::function<void(Ui&)> compose) {
    if (!ui_->stack_.empty() || !compose)
        throw std::invalid_argument("EUI: reactiveContent requires a top-level layout and a callback");
    auto& root = ui_->reactiveRoots_[element_->id];
    root = {std::move(compose), std::make_shared<eui::detail::SignalObserver>(), ui_->scopeStack_};
    if (const auto& parent = eui::detail::SignalReads::current) root.observer->wake = parent->wake;
    eui::detail::SignalReads reads(root.observer);
    return content([&] { root.compose(*ui_); });
}

inline LoaderBuilder::LoaderBuilder(Ui& ui, std::string id)
    : ui_(&ui), id_(std::move(id)) {}

template <typename Fn>
LoaderBuilder& LoaderBuilder::content(Fn&& compose) {
    if (ui_ == nullptr) {
        return *this;
    }
    if (!active_) {
        if (mode_ == LoaderMode::DestroyOnHide) {
            ui_->releaseStateScope(id_);
        }
        return *this;
    }

    ui_->scope(id_, std::forward<Fn>(compose));
    return *this;
}

template <typename Derived>
template <typename Fn>
Derived& BuilderBase<Derived>::content(Fn&& compose) {
    ui_->push(element_);
    struct Restore {
        Ui* ui;
        ~Restore() { ui->pop(); }
    } restore{ui_};
    std::forward<Fn>(compose)();
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::focusGroup(const std::string& id) {
    element_->focusGroup = ui_->resolveId(id);
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::visualStateFrom(const std::string& id, float pressedScaleValue) {
    element_->visualStateSourceId = ui_->resolveId(id);
    element_->pressedScale = std::clamp(pressedScaleValue, 0.80f, 1.0f);
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::hoverOpacityFrom(const std::string& id, float hiddenOpacity, float visibleOpacity) {
    element_->hoverOpacitySourceId = ui_->resolveId(id);
    element_->hoverHiddenOpacity = std::clamp(hiddenOpacity, 0.0f, 1.0f);
    element_->hoverVisibleOpacity = std::clamp(visibleOpacity, 0.0f, 1.0f);
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::runtimePointerTransformFrom(const std::string& id,
                                                           float maxRotateXRadians,
                                                           float maxRotateYRadians,
                                                           float hoverScale,
                                                           float maxTranslateX,
                                                           float maxTranslateY) {
    element_->pointerRuntimeSourceId = ui_->resolveId(id);
    element_->pointerRuntimeMaxRotateX = std::clamp(maxRotateXRadians, -0.80f, 0.80f);
    element_->pointerRuntimeMaxRotateY = std::clamp(maxRotateYRadians, -0.80f, 0.80f);
    element_->pointerRuntimeAmount = std::max({
        std::abs(element_->pointerRuntimeMaxRotateX),
        std::abs(element_->pointerRuntimeMaxRotateY),
        std::abs(maxTranslateX),
        std::abs(maxTranslateY)
    });
    element_->pointerRuntimeHoverScale = std::clamp(hoverScale, 0.50f, 2.0f);
    element_->pointerRuntimeTranslate = {maxTranslateX, maxTranslateY};
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::runtimePointerTiltFrom(const std::string& id, float maxTiltRadians, float hoverScale) {
    const float tilt = std::clamp(maxTiltRadians, 0.0f, 0.80f);
    runtimePointerTransformFrom(id, tilt, tilt, hoverScale);
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::scrollState(const std::string& id, double offset, double maxOffset, float step) {
    element_->scrollStateId = ui_->resolveId(id);
    element_->scrollOffset = std::max(0.0, offset);
    element_->scrollMaxOffset = std::max(0.0, maxOffset);
    element_->scrollStep = std::max(1.0f, step);
    element_->interactive = true;
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::scrollContentFrom(const std::string& id, double origin) {
    element_->scrollContentSourceId = ui_->resolveId(id);
    element_->scrollContentOrigin = origin;
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::scrollDragFrom(const std::string& id, float travel) {
    element_->scrollDragSourceId = ui_->resolveId(id);
    element_->scrollDragTravel = std::max(0.0f, travel);
    element_->interactive = true;
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::scrollThumbFrom(const std::string& id, float travel) {
    element_->scrollThumbSourceId = ui_->resolveId(id);
    element_->scrollThumbTravel = std::max(0.0f, travel);
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::sliderState(const std::string& id,
                                           float value,
                                           float width,
                                           float knobSize,
                                           std::function<void(float)> callback, float step) {
    element_->sliderStateId = ui_->resolveId(id);
    element_->sliderValue = std::clamp(value, 0.0f, 1.0f);
    element_->sliderStep = std::isfinite(step) && step > 0 ? step : 0;
    element_->sliderWidth = std::max(0.0f, width);
    element_->sliderKnobSize = std::max(0.0f, knobSize);
    element_->onSliderValueChanged = std::move(callback);
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::sliderInputFrom(const std::string& id) {
    element_->sliderInputSourceId = ui_->resolveId(id);
    element_->interactive = true;
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::sliderFillFrom(const std::string& id) {
    element_->sliderFillSourceId = ui_->resolveId(id);
    return self();
}

template <typename Derived>
Derived& BuilderBase<Derived>::sliderKnobFrom(const std::string& id) {
    element_->sliderKnobSourceId = ui_->resolveId(id);
    return self();
}

} // namespace core::dsl
