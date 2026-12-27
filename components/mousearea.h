#pragma once

#include "components/layout.h"

#include "core/dsl.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

namespace components {

/** @brief MouseArea 局部与窗口指针坐标，以及当前区域边界。 */
struct MouseEvent {
    /** @brief 横向坐标，单位遵循所属类型。 */
    float x = 0.0f;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    float y = 0.0f;
    /** @brief 窗口坐标系横向逻辑位置。 */
    float globalX = 0.0f;
    /** @brief 窗口坐标系纵向逻辑位置。 */
    float globalY = 0.0f;
    /** @brief 本事件横向位移。 */
    float deltaX = 0.0f;
    /** @brief 本事件纵向位移。 */
    float deltaY = 0.0f;
    /** @brief 当前区域边界。 */
    core::Rect bounds;
    /** @brief 输入动作阶段。 */
    core::PointerAction action = core::PointerAction::Move;
    /** @brief 引发事件或拥有捕获的鼠标按钮。 */
    core::PointerButton button = core::PointerButton::None;
    /** @brief 当前按下的按钮集合。 */
    core::PointerButtons buttons;
    /** @brief 事件发生时的键盘修饰状态。 */
    core::KeyModifiers modifiers;
    /** @brief 指针是否仍在交互区域内。 */
    bool inside = false;
};

/** @brief MouseArea 拖动增量与从按下位置起累计的逻辑位移。 */
struct MouseDragEvent : MouseEvent {
    /** @brief 从本次拖动起点累计的横向逻辑位移。 */
    float totalX = 0.0f;
    /** @brief 从本次拖动起点累计的纵向逻辑位移。 */
    float totalY = 0.0f;
};

/** @brief MouseArea 归一化后的滚动距离。 */
struct MouseScrollEvent {
    /** @brief 本事件横向位移。 */
    float deltaX = 0.0f;
    /** @brief 本事件纵向位移。 */
    float deltaY = 0.0f;
    /** @brief 横向滚动步进量。 */
    float stepX = 0.0f;
    /** @brief 纵向滚动步进量。 */
    float stepY = 0.0f;
};

/** @brief 指针交互区域声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class MouseAreaBuilder : public ComponentLayout<MouseAreaBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    MouseAreaBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~MouseAreaBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    MouseAreaBuilder& x(float value) { x_ = value; hasX_ = true; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    MouseAreaBuilder& y(float value) { y_ = value; hasY_ = true; return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    MouseAreaBuilder& position(float xValue, float yValue) { return x(xValue).y(yValue); }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    MouseAreaBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 指定固定逻辑宽度，不自动裁剪超出的绘制内容。 */
    MouseAreaBuilder& width(float value) { width_ = value; return *this; }
    /** @brief 指定固定逻辑高度，不自动裁剪超出的绘制内容。 */
    MouseAreaBuilder& height(float value) { height_ = value; return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    MouseAreaBuilder& zIndex(int value) { zIndex_ = value; hasZIndex_ = true; return *this; }
    /** @brief 设置圆角的逻辑半径。 */
    MouseAreaBuilder& radius(float value) { radius_ = std::max(0.0f, value); return *this; }
    /** @brief 指定当前图元颜色；分量使用 0..1 的 RGBA。 */
    MouseAreaBuilder& color(const core::Color& value) { color_ = value; return *this; }
    /** @brief 指定指针悬停在交互节点上时的光标形状。 */
    MouseAreaBuilder& cursor(core::CursorShape value) { cursor_ = value; return *this; }
    /** @brief 设置禁用状态，阻止该控件的正常用户操作。 */
    MouseAreaBuilder& disabled(bool value = true) { disabled_ = value; return *this; }
    /** @brief 按下该交互节点时保留已有键盘焦点。 */
    MouseAreaBuilder& preserveFocusOnPress(bool value = true) { preserveFocusOnPress_ = value; return *this; }
    /** @brief 指定允许触发交互的鼠标按钮集合；默认接受左键。 */
    MouseAreaBuilder& acceptedButtons(core::PointerButtons value) { acceptedButtons_ = value; return *this; }
    /** @brief 指定滚动步进对应的逻辑距离。 */
    MouseAreaBuilder& scrollStep(float value) { scrollStep_ = std::max(0.0f, value); return *this; }
    /** @brief 限制一次滚动事件累积的步进距离。 */
    MouseAreaBuilder& maxScrollStep(float value) { maxScrollStep_ = std::max(0.0f, value); return *this; }
    /** @brief 指定识别拖动前的最小逻辑距离。 */
    MouseAreaBuilder& dragThreshold(float value) { dragThreshold_ = std::max(0.0f, value); return *this; }
    /** @brief 拖动结束后抑制同一次按压生成的点击。 */
    MouseAreaBuilder& suppressClickAfterDrag(bool value = true) { suppressClickAfterDrag_ = value; return *this; }

    /** @brief 绑定满足点击条件的轻触回调。 */
    MouseAreaBuilder& onTap(std::function<void()> callback) { onClick_ = std::move(callback); return *this; }
    /** @brief 绑定满足点击条件的轻触回调。 */
    MouseAreaBuilder& onTap(std::function<void(const MouseEvent&)> callback) { onClickAt_ = std::move(callback); return *this; }
    /** @brief 绑定被接受的指针按下回调。 */
    MouseAreaBuilder& onPress(std::function<void(const MouseEvent&)> callback) { onPress_ = std::move(callback); return *this; }
    /** @brief 绑定捕获指针释放回调。 */
    MouseAreaBuilder& onRelease(std::function<void(const MouseEvent&)> callback) { onRelease_ = std::move(callback); return *this; }
    /** @brief 绑定悬停状态变化回调，参数表示是否进入。 */
    MouseAreaBuilder& onHover(std::function<void(bool)> callback) { onHover_ = std::move(callback); return *this; }
    /** @brief 绑定指针进入当前区域的通知。 */
    MouseAreaBuilder& onEnter(std::function<void()> callback) { onEnter_ = std::move(callback); return *this; }
    /** @brief 绑定指针离开区域时的回调。 */
    MouseAreaBuilder& onLeave(std::function<void()> callback) { onLeave_ = std::move(callback); return *this; }
    /** @brief 绑定指针移动回调；bool 返回值用于报告是否处理。 */
    MouseAreaBuilder& onMove(std::function<bool(const MouseEvent&)> callback) { onMove_ = std::move(callback); return *this; }
    /** @brief 绑定指针移动通知，回调执行后按已处理事件上报。 */
    template <typename Callback,
              typename = std::enable_if_t<!std::is_convertible_v<Callback, std::function<bool(const MouseEvent&)>>>>
    MouseAreaBuilder& onMove(Callback callback) {
        onMove_ = [callback = std::move(callback)](const MouseEvent& event) mutable {
            callback(event);
            return true;
        };
        return *this;
    }
    /** @brief 绑定拖动距离超过阈值后的开始回调。 */
    MouseAreaBuilder& onDragStart(std::function<void(const MouseEvent&)> callback) { onDragStart_ = std::move(callback); return *this; }
    /** @brief 绑定拖动回调；捕获按钮与增量由事件携带。 */
    MouseAreaBuilder& onDrag(std::function<void(const MouseDragEvent&)> callback) { onDrag_ = std::move(callback); return *this; }
    /** @brief 绑定拖动结束回调。 */
    MouseAreaBuilder& onDragEnd(std::function<void(const MouseDragEvent&)> callback) { onDragEnd_ = std::move(callback); return *this; }
    /** @brief 绑定滚轮或触摸滚动回调。 */
    MouseAreaBuilder& onScroll(std::function<void(const MouseScrollEvent&)> callback) { onScroll_ = std::move(callback); return *this; }
    /** @brief 绑定上下文菜单请求；事件中包含指针位置与按钮。 */
    MouseAreaBuilder& onContextMenu(std::function<void(const MouseEvent&)> callback) { onContextMenu_ = std::move(callback); return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        MouseAreaState* state = &ui_.state<MouseAreaState>(id_);
        const float safeWidth = std::max(1.0f, width_);
        const float safeHeight = std::max(1.0f, height_);
        const float scrollStep = scrollStep_;
        const float maxScrollStep = maxScrollStep_;
        const float dragThreshold = dragThreshold_;
        const bool suppressClickAfterDrag = suppressClickAfterDrag_;
        const std::function<void()> onClick = onClick_;
        const std::function<void(const MouseEvent&)> onClickAt = onClickAt_;
        const std::function<void(const MouseEvent&)> onPress = onPress_;
        const std::function<void(const MouseEvent&)> onRelease = onRelease_;
        const std::function<void(bool)> onHover = onHover_;
        const std::function<void()> onEnter = onEnter_;
        const std::function<void()> onLeave = onLeave_;
        const std::function<bool(const MouseEvent&)> onMove = onMove_;
        const std::function<void(const MouseEvent&)> onDragStart = onDragStart_;
        const std::function<void(const MouseDragEvent&)> onDrag = onDrag_;
        const std::function<void(const MouseDragEvent&)> onDragEnd = onDragEnd_;
        const std::function<void(const MouseScrollEvent&)> onScroll = onScroll_;
        const std::function<void(const MouseEvent&)> onContextMenu = onContextMenu_;

        auto area = layoutRoot(ui_.rect(id_));
        if (hasX_) {
            area.x(x_);
        }
        if (hasY_) {
            area.y(y_);
        }
        if (hasZIndex_) {
            area.zIndex(zIndex_);
        }

        area.size(safeWidth, safeHeight)
            .color(color_)
            .radius(radius_)
            .disabled(disabled_)
            .preserveFocusOnPress(preserveFocusOnPress_)
            .acceptedButtons(acceptedButtons_)
            .dragThreshold(dragThreshold)
            .interactive()
            .cursor(cursor_);

        if (onClick || onClickAt || onPress || onDragStart || onDrag || onDragEnd || onRelease) {
            area.onPress([state, safeWidth, safeHeight, onPress](const core::PointerEvent& event, const core::Rect& bounds) {
                state->bounds = bounds;
                state->width = safeWidth;
                state->height = safeHeight;
                state->pressed = true;
                state->dragging = false;
                state->dragged = false;
                state->lastDrag = {};
                state->lastEvent = makeMouseEvent(event, bounds, safeWidth, safeHeight);
                state->pressEvent = state->lastEvent;
                if (onPress) {
                    onPress(state->lastEvent);
                }
            });
        }

        if (onClick || onClickAt || onRelease || onDragEnd) {
            area.onRelease([state, onClick, onClickAt, onRelease, onDragEnd, suppressClickAfterDrag](const core::PointerEvent& event, const core::Rect& bounds) {
                state->lastEvent = makeMouseEvent(event, bounds, state->width, state->height);
                if (event.action == core::PointerAction::Release &&
                    state->lastEvent.inside &&
                    (!suppressClickAfterDrag || !state->dragged)) {
                    if (onClick) {
                        onClick();
                    }
                    if (onClickAt) {
                        onClickAt(state->lastEvent);
                    }
                }
                if (onRelease) {
                    onRelease(state->lastEvent);
                }
                if (onDragEnd && state->dragging) {
                    MouseDragEvent drag = makeMouseDragEvent(event, state->bounds, state->width, state->height, 0.0, 0.0);
                    drag.totalX = state->lastDrag.totalX;
                    drag.totalY = state->lastDrag.totalY;
                    onDragEnd(drag);
                }
                state->pressed = false;
                state->dragging = false;
            });
        }

        if (onHover || onEnter || onLeave) {
            area.onHover([onHover, onEnter, onLeave](bool hover) {
                if (onHover) {
                    onHover(hover);
                }
                if (hover && onEnter) {
                    onEnter();
                }
                if (!hover && onLeave) {
                    onLeave();
                }
            });
        }

        if (onMove) {
            area.onMove([safeWidth, safeHeight, onMove](const core::PointerEvent& event, const core::Rect& bounds) {
                return onMove(makeMouseEvent(event, bounds, safeWidth, safeHeight));
            });
        }

        if (onDrag || onDragStart || onDragEnd) {
            area.onDrag([state, safeWidth, safeHeight, onDrag, onDragStart](const core::dsl::DragEvent& event) {
                if (state->bounds.width <= 0.0f || state->bounds.height <= 0.0f) {
                    state->bounds = {0.0f, 0.0f, safeWidth, safeHeight};
                    state->width = safeWidth;
                    state->height = safeHeight;
                }
                MouseDragEvent drag = makeMouseDragEvent(event, state->bounds, state->width, state->height);
                state->dragged = true;
                if (!state->dragging) {
                    if (onDragStart) {
                        onDragStart(state->pressEvent);
                    }
                    state->dragging = true;
                }
                state->lastEvent = drag;
                state->lastDrag = drag;
                if (onDrag) {
                    onDrag(drag);
                }
            });
        }

        if (onScroll) {
            area.onScroll([onScroll, scrollStep, maxScrollStep](const core::ScrollEvent& event) {
                MouseScrollEvent scroll;
                scroll.deltaX = static_cast<float>(event.x);
                scroll.deltaY = static_cast<float>(event.y);
                scroll.stepX = std::clamp(scroll.deltaX, -maxScrollStep, maxScrollStep) * scrollStep;
                scroll.stepY = std::clamp(scroll.deltaY, -maxScrollStep, maxScrollStep) * scrollStep;
                onScroll(scroll);
            });
        }

        if (onContextMenu) {
            area.onContextMenu([safeWidth, safeHeight, onContextMenu](const core::PointerEvent& event, const core::Rect& bounds) {
                onContextMenu(makeMouseEvent(event, bounds, safeWidth, safeHeight));
            });
        }

        area.build();
    }

private:
    struct MouseAreaState {
        core::Rect bounds;
        float width = 1.0f;
        float height = 1.0f;
        bool pressed = false;
        bool dragging = false;
        bool dragged = false;
        MouseEvent pressEvent;
        MouseEvent lastEvent;
        MouseDragEvent lastDrag;
    };

    static float scaleFor(float actual, float expected) {
        return actual > 0.0f && expected > 0.0f ? actual / expected : 1.0f;
    }

    static MouseEvent makeMouseEvent(const core::PointerEvent& event, const core::Rect& bounds, float width, float height) {
        const float scaleX = scaleFor(bounds.width, width);
        const float scaleY = scaleFor(bounds.height, height);
        MouseEvent result;
        result.x = static_cast<float>((event.x - bounds.x) / std::max(0.001f, scaleX));
        result.y = static_cast<float>((event.y - bounds.y) / std::max(0.001f, scaleY));
        result.globalX = static_cast<float>(event.x / std::max(0.001f, scaleX));
        result.globalY = static_cast<float>(event.y / std::max(0.001f, scaleY));
        result.deltaX = static_cast<float>(event.deltaX / std::max(0.001f, scaleX));
        result.deltaY = static_cast<float>(event.deltaY / std::max(0.001f, scaleY));
        result.bounds = {
            static_cast<float>(bounds.x / std::max(0.001f, scaleX)),
            static_cast<float>(bounds.y / std::max(0.001f, scaleY)),
            width,
            height
        };
        result.action = event.action;
        result.button = event.button;
        result.buttons = event.buttons;
        result.modifiers = event.modifiers;
        result.inside = result.x >= 0.0f && result.y >= 0.0f && result.x <= width && result.y <= height;
        return result;
    }

    static MouseDragEvent makeMouseDragEvent(const core::dsl::DragEvent& event, const core::Rect& bounds, float width, float height) {
        const float scaleX = scaleFor(bounds.width, width);
        const float scaleY = scaleFor(bounds.height, height);
        MouseDragEvent result;
        result.x = static_cast<float>((event.x - bounds.x) / std::max(0.001f, scaleX));
        result.y = static_cast<float>((event.y - bounds.y) / std::max(0.001f, scaleY));
        result.globalX = static_cast<float>(event.x / std::max(0.001f, scaleX));
        result.globalY = static_cast<float>(event.y / std::max(0.001f, scaleY));
        result.deltaX = static_cast<float>(event.deltaX / std::max(0.001f, scaleX));
        result.deltaY = static_cast<float>(event.deltaY / std::max(0.001f, scaleY));
        result.totalX = static_cast<float>(event.totalX / std::max(0.001f, scaleX));
        result.totalY = static_cast<float>(event.totalY / std::max(0.001f, scaleY));
        result.bounds = {
            static_cast<float>(bounds.x / std::max(0.001f, scaleX)),
            static_cast<float>(bounds.y / std::max(0.001f, scaleY)),
            width,
            height
        };
        result.action = core::PointerAction::Move;
        result.button = event.button;
        result.buttons = event.buttons;
        result.modifiers = event.modifiers;
        result.inside = result.x >= 0.0f && result.y >= 0.0f && result.x <= width && result.y <= height;
        return result;
    }

    static MouseDragEvent makeMouseDragEvent(const core::PointerEvent& event,
                                             const core::Rect& bounds,
                                             float width,
                                             float height,
                                             double totalX,
                                             double totalY) {
        MouseDragEvent result;
        static_cast<MouseEvent&>(result) = makeMouseEvent(event, bounds, width, height);
        const float scaleX = scaleFor(bounds.width, width);
        const float scaleY = scaleFor(bounds.height, height);
        result.totalX = static_cast<float>(totalX / std::max(0.001f, scaleX));
        result.totalY = static_cast<float>(totalY / std::max(0.001f, scaleY));
        return result;
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    core::Color color_ = {0.0f, 0.0f, 0.0f, 0.0f};
    core::CursorShape cursor_ = core::CursorShape::Hand;
    std::function<void()> onClick_;
    std::function<void(const MouseEvent&)> onClickAt_;
    std::function<void(const MouseEvent&)> onPress_;
    std::function<void(const MouseEvent&)> onRelease_;
    std::function<void(bool)> onHover_;
    std::function<void()> onEnter_;
    std::function<void()> onLeave_;
    std::function<bool(const MouseEvent&)> onMove_;
    std::function<void(const MouseEvent&)> onDragStart_;
    std::function<void(const MouseDragEvent&)> onDrag_;
    std::function<void(const MouseDragEvent&)> onDragEnd_;
    std::function<void(const MouseScrollEvent&)> onScroll_;
    std::function<void(const MouseEvent&)> onContextMenu_;
    float x_ = 0.0f;
    float y_ = 0.0f;
    float width_ = 1.0f;
    float height_ = 1.0f;
    float radius_ = 0.0f;
    float scrollStep_ = 1.0f;
    float maxScrollStep_ = 1.0f;
    float dragThreshold_ = 2.0f;
    core::PointerButtons acceptedButtons_ = core::PointerButton::Left;
    int zIndex_ = 0;
    bool hasX_ = false;
    bool hasY_ = false;
    bool hasZIndex_ = false;
    bool disabled_ = false;
    bool preserveFocusOnPress_ = false;
    bool suppressClickAfterDrag_ = true;
};

/** @brief 创建指针交互区域构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline MouseAreaBuilder mouseArea(core::dsl::Ui& ui, const std::string& id) {
    return MouseAreaBuilder(ui, id);
}

} // namespace components
