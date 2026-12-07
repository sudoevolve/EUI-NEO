#pragma once

#include "core/render/render_types.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace core {

/** @brief 交互节点请求的指针光标形状。 */
enum class CursorShape {
    Arrow /**< 标准箭头光标。 */,
    Hand /**< 可点击手形光标。 */
};

/** @brief 平台无关逻辑键，文本内容仍通过 TextInputEvent 提交。 */
enum class InputKey : std::uint16_t {
    Unknown /**< 平台没有映射出的逻辑键。 */,
    Backspace /**< 删除光标前的内容。 */, Tab /**< Tab 导航键。 */, Enter /**< 确认键。 */, Escape /**< 取消或退出键。 */, Space /**< 空格键。 */,
    Insert /**< Insert 键。 */, Delete /**< 删除光标后的内容。 */, Home /**< 起始位置键。 */, End /**< 末尾位置键。 */, PageUp /**< 向上翻页。 */, PageDown /**< 向下翻页。 */,
    Left /**< 左方向键或左侧位置。 */, Right /**< 右方向键或右侧位置。 */, Up /**< 上方向键。 */, Down /**< 下方向键。 */,
    PrintScreen /**< 截屏键。 */, ScrollLock /**< 滚动锁定键。 */, Pause /**< 暂停键。 */, CapsLock /**< 大写锁定键。 */, NumLock /**< 数字锁定键。 */,
    LeftShift /**< 左 Shift。 */, RightShift /**< 右 Shift。 */, LeftControl /**< 左 Ctrl。 */, RightControl /**< 右 Ctrl。 */,
    LeftAlt /**< 左 Alt/Option。 */, RightAlt /**< 右 Alt/Option。 */, LeftSuper /**< 左 Super/Command。 */, RightSuper /**< 右 Super/Command。 */, Menu /**< 上下文菜单键。 */,
    Digit0 /**< 主键区数字 0。 */, Digit1 /**< 主键区数字 1。 */, Digit2 /**< 主键区数字 2。 */, Digit3 /**< 主键区数字 3。 */, Digit4 /**< 主键区数字 4。 */,
    Digit5 /**< 主键区数字 5。 */, Digit6 /**< 主键区数字 6。 */, Digit7 /**< 主键区数字 7。 */, Digit8 /**< 主键区数字 8。 */, Digit9 /**< 主键区数字 9。 */,
    A /**< A 字母键。 */, B /**< B 字母键。 */, C /**< C 字母键。 */, D /**< D 字母键。 */, E /**< E 字母键。 */, F /**< F 字母键。 */, G /**< G 字母键。 */, H /**< H 字母键。 */, I /**< I 字母键。 */, J /**< J 字母键。 */, K /**< K 字母键。 */, L /**< L 字母键。 */, M /**< M 字母键。 */,
    N /**< N 字母键。 */, O /**< O 字母键。 */, P /**< P 字母键。 */, Q /**< Q 字母键。 */, R /**< R 字母键。 */, S /**< S 字母键。 */, T /**< T 字母键。 */, U /**< U 字母键。 */, V /**< V 字母键。 */, W /**< W 字母键。 */, X /**< X 字母键。 */, Y /**< Y 字母键。 */, Z /**< Z 字母键。 */,
    Apostrophe /**< 单引号物理键。 */, Comma /**< 逗号物理键。 */, Minus /**< 减号物理键。 */, Period /**< 句点物理键。 */, Slash /**< 正斜杠物理键。 */, Semicolon /**< 分号物理键。 */, Equal /**< 等号物理键。 */,
    LeftBracket /**< 左方括号物理键。 */, Backslash /**< 反斜杠物理键。 */, RightBracket /**< 右方括号物理键。 */, GraveAccent /**< 反引号物理键。 */,
    F1 /**< F1 功能键。 */, F2 /**< F2 功能键。 */, F3 /**< F3 功能键。 */, F4 /**< F4 功能键。 */, F5 /**< F5 功能键。 */, F6 /**< F6 功能键。 */, F7 /**< F7 功能键。 */, F8 /**< F8 功能键。 */, F9 /**< F9 功能键。 */, F10 /**< F10 功能键。 */, F11 /**< F11 功能键。 */, F12 /**< F12 功能键。 */,
    F13 /**< F13 功能键。 */, F14 /**< F14 功能键。 */, F15 /**< F15 功能键。 */, F16 /**< F16 功能键。 */, F17 /**< F17 功能键。 */, F18 /**< F18 功能键。 */, F19 /**< F19 功能键。 */, F20 /**< F20 功能键。 */, F21 /**< F21 功能键。 */, F22 /**< F22 功能键。 */, F23 /**< F23 功能键。 */, F24 /**< F24 功能键。 */,
    Numpad0 /**< 数字键盘数字 0。 */, Numpad1 /**< 数字键盘数字 1。 */, Numpad2 /**< 数字键盘数字 2。 */, Numpad3 /**< 数字键盘数字 3。 */, Numpad4 /**< 数字键盘数字 4。 */,
    Numpad5 /**< 数字键盘数字 5。 */, Numpad6 /**< 数字键盘数字 6。 */, Numpad7 /**< 数字键盘数字 7。 */, Numpad8 /**< 数字键盘数字 8。 */, Numpad9 /**< 数字键盘数字 9。 */,
    NumpadDecimal /**< 数字键盘小数点。 */, NumpadDivide /**< 数字键盘除号。 */, NumpadMultiply /**< 数字键盘乘号。 */, NumpadSubtract /**< 数字键盘减号。 */,
    NumpadAdd /**< 数字键盘加号。 */, NumpadEnter /**< 数字键盘确认。 */, NumpadEqual /**< 数字键盘等号。 */,
    Count /**< 逻辑键枚举数量，不是可输入的键。 */
};

/** @brief 键按下、重复与释放动作。 */
enum class KeyAction {
    Press /**< 按下阶段。 */,
    Repeat /**< 系统重复按键阶段。 */,
    Release /**< 释放阶段。 */
};

/** @brief 按键修饰状态；shortcut 按平台解释 Ctrl 或 Command。 */
struct KeyModifiers {
    /** @brief Ctrl 修饰状态。 */
    bool control = false;
    /** @brief Shift 修饰状态。 */
    bool shift = false;
    /** @brief Alt/Option 修饰状态。 */
    bool alt = false;
    /** @brief Super/Command 修饰状态。 */
    bool super = false;
    /** @brief Caps Lock 状态。 */
    bool capsLock = false;
    /** @brief Num Lock 状态。 */
    bool numLock = false;

    /** @brief 查询当前修饰键是否包含平台默认快捷键修饰键。 */
    bool shortcut() const {
#if defined(__APPLE__)
        return super;
#else
        return control;
#endif
    }
};

/** @brief 逻辑键事件；与字符输入分离，包含动作、扫描码及修饰键。 */
struct KeyEvent {
    /** @brief 平台映射后的逻辑键；实际输入文本由 TextInputEvent 提供。 */
    InputKey key = InputKey::Unknown;
    /** @brief 输入动作阶段。 */
    KeyAction action = KeyAction::Press;
    /** @brief 事件发生时的键盘修饰状态。 */
    KeyModifiers modifiers;
    /** @brief 平台原始扫描码，不等同于 Unicode 字符。 */
    int scanCode = 0;

    /** @brief 查询按键或指针是否处于按下阶段。 */
    bool isDown() const {
        return action == KeyAction::Press || action == KeyAction::Repeat;
    }
};

/** @brief UTF-8 文字、粘贴或 IME 组合输入；组合文本不能直接视为已提交正文。 */
struct TextInputEvent {
    /** @brief 本次已提交的 UTF-8 文本，不含尚未确认的 IME 组合内容。 */
    std::string text;
    /** @brief 粘贴的 UTF-8 文本。 */
    std::string pasteText;
    /** @brief 尚未提交的 IME 组合文本。 */
    std::string compositionText;
    /** @brief 当前是否仍在 IME 组合阶段。 */
    bool composing = false;
    /** @brief IME 组合内容或阶段是否发生变化。 */
    bool compositionChanged = false;

    /** @brief 查询本次文字或 IME 事件是否包含有效输入。 */
    bool hasInput() const {
        return !text.empty() || !pasteText.empty() || compositionChanged || composing ||
               !compositionText.empty();
    }
};

/** @brief 可组合的指针按钮标志。 */
enum class PointerButton : std::uint8_t {
    None /**< 不启用该类型或标志。 */,
    Left /**< 鼠标左键。 */,
    Middle /**< 中键。 */,
    Right /**< 鼠标右键。 */,
    X1 /**< 第一个扩展侧键。 */,
    X2 /**< 第二个扩展侧键。 */
};

/** @brief 可组合的指针按钮位集合。 */
class PointerButtons {
public:
    /** @brief 可组合的指针按钮位集合。 */
    constexpr PointerButtons() = default;
    /** @brief 可组合的指针按钮位集合。 */
    constexpr PointerButtons(PointerButton button) : bits_(bit(button)) {}

    /** @brief 查询当前按钮位集合是否包含指定按钮。 */
    constexpr bool contains(PointerButton button) const {
        return button != PointerButton::None && (bits_ & bit(button)) != 0;
    }

    /** @brief 查询按钮位集合是否为空。 */
    constexpr bool empty() const { return bits_ == 0; }

    /** @brief 按 down 标志添加或清除指定按钮位。 */
    void set(PointerButton button, bool down) {
        if (button == PointerButton::None) {
            return;
        }
        if (down) {
            bits_ |= bit(button);
        } else {
            bits_ &= ~bit(button);
        }
    }

    /** @brief 合并位标志集合，不改变输入。 */
    friend constexpr PointerButtons operator|(PointerButtons left, PointerButtons right) {
        return PointerButtons(left.bits_ | right.bits_);
    }

    /** @brief 比较两个按钮位集合是否完全相同。 */
    friend constexpr bool operator==(PointerButtons left, PointerButtons right) {
        return left.bits_ == right.bits_;
    }

    /** @brief 比较两个按钮位集合是否不同。 */
    friend constexpr bool operator!=(PointerButtons left, PointerButtons right) {
        return !(left == right);
    }

private:
    explicit constexpr PointerButtons(std::uint32_t bits) : bits_(bits) {}

    static constexpr std::uint32_t bit(PointerButton button) {
        return button == PointerButton::None
            ? 0u
            : 1u << (static_cast<std::uint32_t>(button) - 1u);
    }

    std::uint32_t bits_ = 0;
};

/** @brief 合并位标志集合，不改变输入。 */
constexpr PointerButtons operator|(PointerButton left, PointerButton right) {
    return PointerButtons(left) | PointerButtons(right);
}

/** @brief 指针移动、按下与释放动作。 */
enum class PointerAction {
    Move /**< 指针移动。 */,
    Press /**< 按下阶段。 */,
    Release /**< 释放阶段。 */,
    Cancel /**< 取消当前按压或手势。 */
};

/** @brief 窗口指针事件，包含当前坐标、动作、捕获按钮及修饰键。 */
struct PointerEvent {
    /** @brief 横向坐标，单位遵循所属类型。 */
    double x = 0.0;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    double y = 0.0;
    /** @brief 本事件横向位移。 */
    double deltaX = 0.0;
    /** @brief 本事件纵向位移。 */
    double deltaY = 0.0;
    /** @brief 输入动作阶段。 */
    PointerAction action = PointerAction::Move;
    /** @brief 引发事件或拥有捕获的鼠标按钮。 */
    PointerButton button = PointerButton::None;
    /** @brief 当前按下的按钮集合。 */
    PointerButtons buttons;
    /** @brief 事件发生时的键盘修饰状态。 */
    KeyModifiers modifiers;
    /** @brief 是否来自触摸指针。 */
    bool touch = false;

    /** @brief 查询指定按钮当前是否保持按下，与本事件动作无关。 */
    bool isDown(PointerButton value) const { return buttons.contains(value); }
    /** @brief 查询指针动作是否为按下。 */
    bool isPress(PointerButton value) const {
        return action == PointerAction::Press && button == value;
    }
    /** @brief 查询指针动作是否为释放。 */
    bool isRelease(PointerButton value) const {
        return action == PointerAction::Release && button == value;
    }
};

/** @brief 滚动增量；分别保留步进值与像素增量。 */
struct ScrollEvent {
    /** @brief 横向滚动步进增量；精细像素增量见 pixelX。 */
    double x = 0.0;
    /** @brief 纵向滚动步进增量；精细像素增量见 pixelY。 */
    double y = 0.0;
    /** @brief 滚动横向像素增量。 */
    double pixelX = 0.0;
    /** @brief 滚动纵向像素增量。 */
    double pixelY = 0.0;

    /** @brief 查询当前滚动事件是否包含非零增量。 */
    bool active() const { return x != 0.0 || y != 0.0 || pixelX != 0.0 || pixelY != 0.0; }
};

/** @brief 多指手势的生命周期阶段。 */
enum class GesturePhase {
    Begin /**< 开始手势。 */,
    Update /**< 更新当前手势。 */,
    End /**< 手势正常结束。 */,
    Cancel /**< 取消当前按压或手势。 */
};

/** @brief 多触点手势事件，携带阶段、中心、平移、缩放与旋转变化。 */
struct GestureEvent {
    /** @brief 手势开始、更新、结束或取消阶段。 */
    GesturePhase phase = GesturePhase::Update;
    /** @brief 横向坐标，单位遵循所属类型。 */
    double x = 0.0;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    double y = 0.0;
    /** @brief 本事件横向位移。 */
    double deltaX = 0.0;
    /** @brief 本事件纵向位移。 */
    double deltaY = 0.0;
    /** @brief 缩放比，1 表示不缩放。 */
    double scale = 1.0;
    /** @brief 本次手势的旋转增量，单位为度。 */
    double rotation = 0.0;
    /** @brief 参与当前手势的触点数量。 */
    unsigned int touchCount = 0;
};

/** @brief 外部文件拖入窗口的事件；坐标与 PointerEvent 一致，使用像素单位。 */
struct FileDropEvent {
    /** @brief 被拖入的路径列表，UTF-8 编码，可能为文件或目录。 */
    std::vector<std::string> paths;
    /** @brief 横向坐标，单位遵循所属类型。 */
    double x = 0.0;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    double y = 0.0;
    /** @brief 坐标是否有效；SDL2 Wayland 等无法查询落点的平台为 false。 */
    bool hasPosition = true;
};

/** @brief 节点的 hover、按压、拖动和焦点状态，由 Runtime 更新。 */
struct InteractionState {
    /** @brief 指针是否悬停。 */
    bool hover = false;
    /** @brief 是否保持按压。 */
    bool pressed = false;
    /** @brief 本次更新是否形成有效点击。 */
    bool clicked = false;
    /** @brief 本次更新是否开始按压。 */
    bool pressStarted = false;
    /** @brief 本次更新是否释放按压。 */
    bool released = false;
    /** @brief 当前按压是否已取消。 */
    bool canceled = false;
    /** @brief 本次更新是否处于拖动阶段。 */
    bool drag = false;
    /** @brief 是否处于启用或激活状态。 */
    bool active = false;
    /** @brief 交互状态是否发生变化。 */
    bool changed = false;
    /** @brief 拥有当前按压捕获的按钮。 */
    PointerButton activeButton = PointerButton::None;
    /** @brief 拖动起点横坐标。 */
    double dragStartX = 0.0;
    /** @brief 拖动起点纵坐标。 */
    double dragStartY = 0.0;
    /** @brief 本帧横向拖动增量。 */
    double dragDeltaX = 0.0;
    /** @brief 本帧纵向拖动增量。 */
    double dragDeltaY = 0.0;

    /** @brief 根据命中区域、指针动作和允许按钮更新 hover、按压、拖动及点击标记。 */
    void update(const Rect& bounds,
                const PointerEvent& event,
                bool topmostHover,
                PointerButtons acceptedButtons,
                double dragThreshold = 2.0,
                bool enabled = true) {
        const bool oldHover = hover;
        const bool oldPressed = pressed;
        const bool oldDrag = drag;
        const bool oldActive = active;
        const PointerButton oldActiveButton = activeButton;

        clicked = false;
        pressStarted = false;
        released = false;
        canceled = false;

        if (!enabled) {
            hover = false;
            pressed = false;
            drag = false;
            active = false;
            activeButton = PointerButton::None;
            dragDeltaX = 0.0;
            dragDeltaY = 0.0;
            changed = oldHover != hover || oldPressed != pressed || oldDrag != drag ||
                      oldActive != active || oldActiveButton != activeButton;
            return;
        }

        hover = topmostHover && bounds.contains(event.x, event.y);
        if (!active && hover && event.action == PointerAction::Press &&
            acceptedButtons.contains(event.button)) {
            active = true;
            activeButton = event.button;
            pressStarted = true;
            dragStartX = event.x;
            dragStartY = event.y;
        }

        pressed = active && event.buttons.contains(activeButton);
        dragDeltaX = event.x - dragStartX;
        dragDeltaY = event.y - dragStartY;
        drag = pressed && (std::fabs(dragDeltaX) > dragThreshold ||
                           std::fabs(dragDeltaY) > dragThreshold);

        const bool matchingEnd = active && event.button == activeButton &&
            (event.action == PointerAction::Release || event.action == PointerAction::Cancel);
        if (matchingEnd) {
            released = true;
            canceled = event.action == PointerAction::Cancel;
            clicked = !canceled && hover;
            active = false;
            pressed = false;
            drag = false;
            activeButton = PointerButton::None;
        }

        changed = oldHover != hover || oldPressed != pressed || oldDrag != drag ||
                  oldActive != active || oldActiveButton != activeButton || pressStarted ||
                  released || clicked || canceled;
    }
};

} // namespace core
