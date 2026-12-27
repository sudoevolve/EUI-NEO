#pragma once

#include "components/button.h"
#include "components/mousearea.h"
#include "components/theme.h"
#include "core/dsl.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace modules::keyboard {

/** @brief 屏幕键盘当前显示的字符页。 */
enum class KeyboardMode {
    Letters /**< 字母页。 */,
    Symbols /**< 符号页。 */,
    MoreSymbols /**< 扩展符号页。 */
};

/** @brief 屏幕键盘明暗主题。 */
enum class KeyboardTheme {
    Light /**< 浅色主题。 */,
    Night /**< 夜间主题。 */
};

/** @brief 屏幕键盘的非文字功能操作。 */
enum class KeyboardAction {
    Backspace /**< 删除光标前的内容。 */,
    Enter /**< 确认键。 */,
    Space /**< 空格键。 */,
    ToggleCase /**< 切换字母大小写。 */,
    ToggleLetters /**< 切换到字母页。 */,
    ToggleSymbols /**< 切换符号页。 */,
    Dismiss /**< 请求关闭键盘。 */
};

/** @brief 屏幕键盘的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct KeyboardStyle {
    /** @brief 生成浅色主题参数。 */
    static KeyboardStyle light(core::Color accent = components::theme::defaultPrimary()) {
        KeyboardStyle style;
        style.background = core::mixColor(components::theme::color(0.95f, 0.97f, 1.0f), accent, 0.06f);
        style.key = core::mixColor(components::theme::color(0.91f, 0.95f, 1.0f), accent, 0.10f);
        style.keyHover = core::mixColor(components::theme::color(0.86f, 0.92f, 1.0f), accent, 0.13f);
        style.keyPressed = core::mixColor(components::theme::color(0.78f, 0.88f, 1.0f), accent, 0.18f);
        style.actionKey = core::mixColor(style.key, accent, 0.25f);
        style.actionKeyHover = core::mixColor(style.keyHover, accent, 0.32f);
        style.actionKeyPressed = core::mixColor(style.keyPressed, accent, 0.42f);
        style.primaryKey = accent;
        style.primaryKeyHover = core::mixColor(accent, components::theme::color(1.0f, 1.0f, 1.0f), 0.12f);
        style.primaryKeyPressed = core::mixColor(accent, components::theme::color(0.0f, 0.0f, 0.0f), 0.18f);
        style.text = components::theme::color(0.02f, 0.03f, 0.05f);
        style.primaryText = components::theme::color(0.96f, 0.98f, 1.0f);
        return style;
    }

    /** @brief 生成夜间键盘主题参数。 */
    static KeyboardStyle night(core::Color accent = components::theme::defaultPrimary()) {
        KeyboardStyle style;
        style.background = core::mixColor(components::theme::color(0.08f, 0.09f, 0.11f), accent, 0.07f);
        style.key = core::mixColor(components::theme::color(0.16f, 0.18f, 0.22f), accent, 0.13f);
        style.keyHover = core::mixColor(components::theme::color(0.21f, 0.24f, 0.30f), accent, 0.16f);
        style.keyPressed = core::mixColor(components::theme::color(0.26f, 0.30f, 0.38f), accent, 0.22f);
        style.actionKey = core::mixColor(style.key, accent, 0.22f);
        style.actionKeyHover = core::mixColor(style.keyHover, accent, 0.28f);
        style.actionKeyPressed = core::mixColor(style.keyPressed, accent, 0.20f);
        style.primaryKey = accent;
        style.primaryKeyHover = core::mixColor(accent, components::theme::color(1.0f, 1.0f, 1.0f), 0.16f);
        style.primaryKeyPressed = core::mixColor(accent, components::theme::color(0.0f, 0.0f, 0.0f), 0.24f);
        style.text = components::theme::color(0.95f, 0.97f, 1.0f);
        style.primaryText = components::theme::color(0.98f, 0.99f, 1.0f);
        return style;
    }

    /** @brief 背景填充色。 */
    core::Color background;
    /** @brief 键帽背景色，RGBA 分量使用 0..1。 */
    core::Color key;
    /** @brief 键帽悬停色。 */
    core::Color keyHover;
    /** @brief 键帽按下色。 */
    core::Color keyPressed;
    /** @brief 功能键背景色。 */
    core::Color actionKey;
    /** @brief 功能键悬停色。 */
    core::Color actionKeyHover;
    /** @brief 功能键按下色。 */
    core::Color actionKeyPressed;
    /** @brief 确认键背景色。 */
    core::Color primaryKey;
    /** @brief 确认键悬停色。 */
    core::Color primaryKeyHover;
    /** @brief 确认键按下色。 */
    core::Color primaryKeyPressed;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 确认键文字颜色。 */
    core::Color primaryText;
    /** @brief 圆角逻辑半径。 */
    float radius = 12.0f;
    /** @brief 左上右下的逻辑内边距。 */
    float padding = 10.0f;
    /** @brief 相邻键帽的逻辑间距。 */
    float gap = 8.0f;
    /** @brief 键帽逻辑高度。 */
    float keyHeight = 80.0f;
    /** @brief 逻辑字号，由渲染阶段应用 DPI 与 UI 缩放。 */
    float fontSize = 31.0f;
};

/** @brief 屏幕键盘模式、大小写、主题及文字和功能键回调。 */
struct KeyboardOptions {
    /** @brief 键盘字母、数字或符号等按键布局模式。 */
    KeyboardMode mode = KeyboardMode::Letters;
    /** @brief 键盘明暗主题。 */
    KeyboardTheme theme = KeyboardTheme::Night;
    /** @brief 是否使用大写字母。 */
    bool uppercase = true;
    /** @brief 强调色。 */
    core::Color accent = components::theme::defaultPrimary();
    /** @brief 文字输出回调。 */
    std::function<void(const std::string&)> onText;
    /** @brief 功能键动作回调。 */
    std::function<void(KeyboardAction)> onAction;
};

/** @brief 屏幕键盘面板的逻辑位置与尺寸。 */
struct KeyboardPanelFrame {
    /** @brief 横向坐标，单位遵循所属类型。 */
    float x = 0.0f;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    float y = 0.0f;
    /** @brief 区域宽度，单位遵循所属类型。 */
    float width = 760.0f;
    /** @brief 区域高度，单位遵循所属类型。 */
    float height = 350.0f;
};

/** @brief 键盘面板的显式尺寸、最小尺寸、边距与位置策略。 */
struct KeyboardPanelConfig {
    /** @brief 区域宽度，单位遵循所属类型。 */
    float width = 0.0f;
    /** @brief 区域高度，单位遵循所属类型。 */
    float height = 0.0f;
    /** @brief 横向坐标，单位遵循所属类型。 */
    float x = 0.0f;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    float y = 0.0f;
    /** @brief 是否显式指定面板宽度。 */
    bool hasWidth = false;
    /** @brief 是否显式指定面板高度。 */
    bool hasHeight = false;
    /** @brief 是否显式指定面板位置。 */
    bool hasPosition = false;
    /** @brief 最小区域宽度，0 不限制。 */
    float minWidth = 460.0f;
    /** @brief 最小区域高度，0 不限制。 */
    float minHeight = 260.0f;
    /** @brief 键盘面板与窗口边缘的逻辑间距。 */
    float margin = 16.0f;
};

/** @brief 键盘面板背景、标题、拖动手柄与缩放提示的视觉参数。 */
struct KeyboardPanelStyle {
    /** @brief 生成浅色主题参数。 */
    static KeyboardPanelStyle light(core::Color accent = components::theme::defaultPrimary()) {
        KeyboardPanelStyle style;
        style.panel = {0.93f, 0.965f, 1.0f, 0.98f};
        style.border = {0.72f, 0.78f, 0.88f, 0.72f};
        style.shadow = {true, {0.0f, 12.0f}, 30.0f, 0.0f, {0.10f, 0.14f, 0.22f, 0.16f}};
        style.handle = {0.18f, 0.23f, 0.32f, 0.48f};
        style.resizeHint = core::mixColor(style.handle, accent, 0.35f);
        return style;
    }

    /** @brief 生成夜间键盘主题参数。 */
    static KeyboardPanelStyle night(core::Color accent = components::theme::defaultPrimary()) {
        KeyboardPanelStyle style;
        style.panel = {0.045f, 0.052f, 0.066f, 0.98f};
        style.border = {0.35f, 0.42f, 0.52f, 0.58f};
        style.shadow = {true, {0.0f, 12.0f}, 30.0f, 0.0f, {0.0f, 0.0f, 0.0f, 0.30f}};
        style.handle = {0.94f, 0.97f, 1.0f, 0.92f};
        style.resizeHint = core::mixColor(style.handle, accent, 0.25f);
        return style;
    }

    /** @brief 键盘面板的 RGBA 背景色。 */
    core::Color panel;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 面板拖动手柄的 RGBA 颜色。 */
    core::Color handle;
    /** @brief 缩放角标颜色。 */
    core::Color resizeHint;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 圆角逻辑半径。 */
    float radius = 22.0f;
    /** @brief 左上右下的逻辑内边距。 */
    float padding = 10.0f;
    /** @brief 拖动手柄区域逻辑高度。 */
    float handleZone = 38.0f;
};

/** @brief 键盘与输入业务值的绑定；回调捕获的状态必须保持有效。 */
struct KeyboardInputBinding {
    /** @brief 键盘与输入业务值的绑定；回调捕获的状态必须保持有效。 */
    KeyboardInputBinding(std::string inputId, std::string& inputValue, bool multilineInput = false)
        : id(std::move(inputId)), value(&inputValue), multiline(multilineInput) {}

    /** @brief 作用域内稳定的标识，不应随帧改变。 */
    std::string id;
    /** @brief 借用外部输入值；绑定期间该字符串必须保持有效。 */
    std::string* value = nullptr;
    /** @brief 是否允许输入目标接收多行文字。 */
    bool multiline = false;
};

/** @brief 屏幕键盘声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class KeyboardBuilder {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    KeyboardBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~KeyboardBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    KeyboardBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 选择当前对象的运行或显示模式。 */
    KeyboardBuilder& mode(KeyboardMode value) { mode_ = value; return *this; }
    /** @brief 控制字符或数值字母是否使用大写。 */
    KeyboardBuilder& uppercase(bool value) { uppercase_ = value; return *this; }
    /** @brief 选择键盘主题与可选强调色，更新键帽及面板视觉样式。 */
    KeyboardBuilder& theme(KeyboardTheme value) {
        return theme(value, components::theme::defaultPrimary());
    }
    /** @brief 选择键盘主题与可选强调色，更新键帽及面板视觉样式。 */
    KeyboardBuilder& theme(KeyboardTheme value, core::Color accent) {
        style_ = value == KeyboardTheme::Night ? KeyboardStyle::night(accent) : KeyboardStyle::light(accent);
        return *this;
    }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    KeyboardBuilder& style(const KeyboardStyle& value) { style_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    KeyboardBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 绑定键盘产生的 UTF-8 文字回调。 */
    KeyboardBuilder& onText(std::function<void(const std::string&)> callback) {
        onText_ = std::move(callback);
        return *this;
    }
    /** @brief 绑定退格、确认、切换模式等键盘功能动作。 */
    KeyboardBuilder& onAction(std::function<void(KeyboardAction)> callback) {
        onAction_ = std::move(callback);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const auto rows = mode_ == KeyboardMode::Letters
            ? letterRows()
            : mode_ == KeyboardMode::Symbols ? symbolRows() : moreSymbolRows();
        const float rowCount = static_cast<float>(std::max<std::size_t>(1, rows.size()));
        const float padding = std::max(0.0f, style_.padding);
        const float gap = std::max(0.0f, style_.gap);
        const float availableHeight = std::max(0.0f, height_ - padding * 2.0f - gap * (rowCount - 1.0f));
        const float keyHeight = std::min(style_.keyHeight, availableHeight / rowCount);
        const float startY = padding + std::max(0.0f, (availableHeight / rowCount - keyHeight) * 0.5f);

        ui_.stack(id_)
            .size(width_, height_)
            .content([&] {
                ui_.rect(id_ + ".background")
                    .size(width_, height_)
                    .color(style_.background)
                    .radius(std::max(18.0f, style_.radius + 8.0f))
                    .transition(transition_)
                    .animate(core::AnimProperty::Color)
                    .build();

                for (std::size_t row = 0; row < rows.size(); ++row) {
                    renderRow(rows[row], static_cast<int>(row), startY + static_cast<float>(row) * (keyHeight + gap), keyHeight);
                }
            })
            .build();
    }

private:
    struct RepeatState {
        bool pressed = false;
        float elapsed = 0.0f;
        float sinceRepeat = 0.0f;
    };

    struct KeySpec {
        std::string label;
        std::string text;
        KeyboardAction action = KeyboardAction::Space;
        float weight = 1.0f;
        bool sendsText = true;
        bool primary = false;
        bool actionKey = false;
    };

    std::vector<std::vector<KeySpec>> letterRows() const {
        const std::vector<std::string> firstRow = uppercase_
            ? std::vector<std::string>{"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"}
            : std::vector<std::string>{"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"};
        const std::vector<std::string> secondRow = uppercase_
            ? std::vector<std::string>{"A", "S", "D", "F", "G", "H", "J", "K", "L"}
            : std::vector<std::string>{"a", "s", "d", "f", "g", "h", "j", "k", "l"};
        const std::vector<std::string> thirdRow = uppercase_
            ? std::vector<std::string>{"Z", "X", "C", "V", "B", "N", "M"}
            : std::vector<std::string>{"z", "x", "c", "v", "b", "n", "m"};

        return {
            textRow(firstRow),
            textRow(secondRow),
            {
                action(uppercase_ ? "ABC" : "abc", KeyboardAction::ToggleCase, 1.4f),
                text(thirdRow[0]), text(thirdRow[1]), text(thirdRow[2]), text(thirdRow[3]),
                text(thirdRow[4]), text(thirdRow[5]), text(thirdRow[6]),
                action("back", KeyboardAction::Backspace, 1.4f)
            },
            {
                action("123", KeyboardAction::ToggleSymbols, 1.2f),
                action("Space", KeyboardAction::Space, 4.3f),
                action("Enter", KeyboardAction::Enter, 1.4f, true),
                action("Hide", KeyboardAction::Dismiss, 1.2f)
            }
        };
    }

    std::vector<std::vector<KeySpec>> symbolRows() const {
        return {
            textRow({"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"}),
            {
                text("@"), text("#"), text("$"), text("_"), text("&"),
                text("-"), text("+"), text("("), text(")"), text("/")
            },
            {
                action("=\\<", KeyboardAction::ToggleSymbols, 1.55f),
                text("*"), text("\""), text("'"), text(":"), text(";"), text("!"), text("?"),
                action("back", KeyboardAction::Backspace, 1.55f)
            },
            {
                action("ABC", KeyboardAction::ToggleLetters, 1.2f),
                action("Space", KeyboardAction::Space, 4.3f),
                action("Enter", KeyboardAction::Enter, 1.4f, true),
                action("Hide", KeyboardAction::Dismiss, 1.2f)
            }
        };
    }

    std::vector<std::vector<KeySpec>> moreSymbolRows() const {
        return {
            {
                text("~"), text("`"), text("|"), text(core::dsl::utf8(0x2022)),
                text(core::dsl::utf8(0x221A)), text(core::dsl::utf8(0x03C0)),
                text(core::dsl::utf8(0x00F7)), text(core::dsl::utf8(0x00D7)),
                text(core::dsl::utf8(0x00A7)), text(core::dsl::utf8(0x0394))
            },
            {
                text(core::dsl::utf8(0x00A3)), text(core::dsl::utf8(0x00A2)),
                text(core::dsl::utf8(0x20AC)), text(core::dsl::utf8(0x00A5)),
                text("^"), text(core::dsl::utf8(0x00B0)), text("="), text("{"), text("}"), text("\\")
            },
            {
                action("?123", KeyboardAction::ToggleSymbols, 1.55f),
                text("%"), text(core::dsl::utf8(0x00A9)), text(core::dsl::utf8(0x00AE)),
                text("TM", core::dsl::utf8(0x2122)), text(core::dsl::utf8(0x2713)),
                text("["), text("]"),
                action("back", KeyboardAction::Backspace, 1.55f)
            },
            {
                action("ABC", KeyboardAction::ToggleLetters, 1.2f),
                action("Space", KeyboardAction::Space, 4.3f),
                action("Enter", KeyboardAction::Enter, 1.4f, true),
                action("Hide", KeyboardAction::Dismiss, 1.2f)
            }
        };
    }

    static std::vector<KeySpec> textRow(const std::vector<std::string>& labels) {
        std::vector<KeySpec> result;
        result.reserve(labels.size());
        for (const std::string& label : labels) {
            result.push_back(text(label));
        }
        return result;
    }

    static KeySpec text(std::string value, float weight = 1.0f) {
        return {value, value, KeyboardAction::Space, weight, true, false, false};
    }

    static KeySpec text(std::string label, std::string value, float weight = 1.0f) {
        return {std::move(label), std::move(value), KeyboardAction::Space, weight, true, false, false};
    }

    static KeySpec action(std::string label, KeyboardAction action, float weight, bool primary = false) {
        return {label, {}, action, weight, false, primary, true};
    }

    static bool repeats(const KeySpec& key) {
        return key.sendsText ||
               key.action == KeyboardAction::Backspace ||
               key.action == KeyboardAction::Space;
    }

    static void dispatchKey(const KeySpec& key,
                            const std::string& textValue,
                            KeyboardAction actionValue,
                            const std::function<void(const std::string&)>& onText,
                            const std::function<void(KeyboardAction)>& onAction) {
        if (key.sendsText) {
            if (onText) {
                onText(textValue);
            }
            return;
        }
        if (onAction) {
            onAction(actionValue);
        }
    }

    void renderRow(const std::vector<KeySpec>& keys, int row, float y, float keyHeight) {
        if (keys.empty()) {
            return;
        }

        float totalWeight = 0.0f;
        for (const KeySpec& key : keys) {
            totalWeight += std::max(0.1f, key.weight);
        }

        const float padding = std::max(0.0f, style_.padding);
        const float gap = std::max(0.0f, style_.gap);
        const float availableWidth = std::max(0.0f, width_ - padding * 2.0f - gap * static_cast<float>(keys.size() - 1));
        const float unit = totalWeight > 0.0f ? availableWidth / totalWeight : availableWidth;
        float x = padding;

        for (std::size_t index = 0; index < keys.size(); ++index) {
            const KeySpec key = keys[index];
            const float keyWidth = std::max(0.0f, unit * std::max(0.1f, key.weight));
            renderKey(key, row, static_cast<int>(index), x, y, keyWidth, keyHeight);
            x += keyWidth + gap;
        }
    }

    void renderKey(const KeySpec& key, int row, int index, float x, float y, float width, float height) {
        components::ButtonStyle buttonStyle;
        buttonStyle.normal = key.primary ? style_.primaryKey : key.actionKey ? style_.actionKey : style_.key;
        buttonStyle.hover = key.primary ? style_.primaryKeyHover : key.actionKey ? style_.actionKeyHover : style_.keyHover;
        buttonStyle.pressed = key.primary ? style_.primaryKeyPressed : key.actionKey ? style_.actionKeyPressed : style_.keyPressed;
        buttonStyle.text = key.primary ? style_.primaryText : style_.text;
        buttonStyle.icon = buttonStyle.text;
        buttonStyle.border = {0.0f, components::theme::color(0.0f, 0.0f, 0.0f, 0.0f)};
        buttonStyle.shadow = {false, {}, 0.0f, 0.0f, {}};
        buttonStyle.radius = style_.radius;
        buttonStyle.pressScale = 0.985f;

        const std::function<void(const std::string&)> onText = onText_;
        const std::function<void(KeyboardAction)> onAction = onAction_;
        const std::string textValue = key.text;
        const KeyboardAction actionValue = key.action;
        const bool repeatable = repeats(key);

        const std::string keyId = id_ + ".key." + std::to_string(row) + "." + std::to_string(index);
        RepeatState* repeat = &ui_.state<RepeatState>(keyId + ".repeat");
        std::function<void(float)> onRepeatFrame;
        if (repeatable && repeat->pressed) {
            onRepeatFrame = [repeat, key, textValue, actionValue, onText, onAction](float deltaSeconds) {
                if (!repeat->pressed) {
                    return;
                }
                constexpr float initialDelay = 0.34f;
                constexpr float repeatInterval = 0.055f;
                repeat->elapsed += std::max(0.0f, deltaSeconds);
                if (repeat->elapsed < initialDelay) {
                    return;
                }
                repeat->sinceRepeat += std::max(0.0f, deltaSeconds);
                while (repeat->sinceRepeat >= repeatInterval) {
                    repeat->sinceRepeat -= repeatInterval;
                    dispatchKey(key, textValue, actionValue, onText, onAction);
                }
            };
        }
        ui_.stack(keyId)
            .x(x)
            .y(y)
            .size(width, height)
            .content([&] {
                components::button(ui_, keyId + ".button")
                    .size(width, height)
                    .text(key.label)
                    .fontSize(style_.fontSize)
                    .style(buttonStyle)
                    .preserveFocusOnPress()
                    .transition(transition_)
                    .onPress([repeat, key, textValue, actionValue, onText, onAction] {
                        repeat->pressed = true;
                        repeat->elapsed = 0.0f;
                        repeat->sinceRepeat = 0.0f;
                        dispatchKey(key, textValue, actionValue, onText, onAction);
                    })
                    .onRelease([repeat] {
                        repeat->pressed = false;
                    })
                    .onFrame(onRepeatFrame)
                    .build();
            })
            .build();
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    KeyboardStyle style_ = KeyboardStyle::night();
    core::Transition transition_ = core::Transition::make(0.10f, core::Ease::OutCubic);
    std::function<void(const std::string&)> onText_;
    std::function<void(KeyboardAction)> onAction_;
    KeyboardMode mode_ = KeyboardMode::Letters;
    bool uppercase_ = true;
    float width_ = 640.0f;
    float height_ = 390.0f;
};

/** @brief 管理键盘模式、大小写与显示状态，向应用转交文字及操作。 */
class KeyboardController {
public:
    /** @brief 显示屏幕键盘并采用传入的模式、主题与事件回调。 */
    void show(KeyboardOptions options = {}) {
        options_ = std::move(options);
        visible_ = true;
    }

    /** @brief 隐藏屏幕键盘。 */
    void hide() {
        visible_ = false;
    }

    /** @brief 查询键盘当前是否显示。 */
    bool visible() const {
        return visible_;
    }

    /** @brief 选择当前对象的运行或显示模式。 */
    KeyboardMode mode() const {
        return options_.mode;
    }

    /** @brief 查询当前是否使用大写字母布局。 */
    bool uppercase() const {
        return options_.uppercase;
    }

    /** @brief 选择屏幕键盘字符页。 */
    void setMode(KeyboardMode value) {
        options_.mode = value;
    }

    /** @brief 设置屏幕键盘字母大小写状态。 */
    void setUppercase(bool value) {
        options_.uppercase = value;
    }

    /** @brief 设置键盘主题与强调色。 */
    void setAppearance(KeyboardTheme theme, core::Color accent = components::theme::defaultPrimary()) {
        options_.theme = theme;
        options_.accent = accent;
    }

    /** @brief 由应用声明本帧界面；screen 为当前可用逻辑尺寸。 */
    void compose(core::dsl::Ui& ui, const std::string& id, float width, float height) {
        if (!visible_) {
            return;
        }

        KeyboardOptions& options = options_;
        KeyboardBuilder(ui, id)
            .size(width, height)
            .mode(options.mode)
            .uppercase(options.uppercase)
            .theme(options.theme, options.accent)
            .onText(options.onText)
            .onAction([this, &options](KeyboardAction action) {
                if (action == KeyboardAction::ToggleCase) {
                    options.uppercase = !options.uppercase;
                } else if (action == KeyboardAction::ToggleLetters) {
                    options.mode = KeyboardMode::Letters;
                } else if (action == KeyboardAction::ToggleSymbols) {
                    options.mode = options.mode == KeyboardMode::Symbols ? KeyboardMode::MoreSymbols : KeyboardMode::Symbols;
                } else if (action == KeyboardAction::Dismiss) {
                    hide();
                }

                if (options.onAction) {
                    options.onAction(action);
                }
            })
            .build();
    }

private:
    KeyboardOptions options_;
    bool visible_ = false;
};

/** @brief 在窗口逻辑边界内组合键盘面板，并管理输入目标绑定。 */
class KeyboardPanelController {
public:
    /** @brief 在窗口逻辑边界内组合键盘面板，并管理输入目标绑定。 */
    KeyboardPanelController() = default;

    /** @brief 在窗口逻辑边界内组合键盘面板，并管理输入目标绑定。 */
    KeyboardPanelController(std::initializer_list<KeyboardInputBinding> bindings) {
        for (const KeyboardInputBinding& binding : bindings) {
            if (binding.value != nullptr) {
                bindInput(binding.id, *binding.value, binding.multiline);
            }
        }
    }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    KeyboardPanelController& size(float width, float height) {
        config_.width = width;
        config_.height = height;
        config_.hasWidth = true;
        config_.hasHeight = true;
        frame_.width = width;
        frame_.height = height;
        return *this;
    }

    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    KeyboardPanelController& position(float x, float y) {
        config_.x = x;
        config_.y = y;
        config_.hasPosition = true;
        frame_.x = x;
        frame_.y = y;
        return *this;
    }

    /** @brief 限制布局的最小宽高；数值使用逻辑单位。 */
    KeyboardPanelController& minSize(float width, float height) {
        config_.minWidth = std::max(1.0f, width);
        config_.minHeight = std::max(1.0f, height);
        return *this;
    }

    /** @brief 设置键盘面板与窗口边缘的逻辑间距，负值按 0 处理。 */
    KeyboardPanelController& margin(float value) {
        config_.margin = std::max(0.0f, value);
        return *this;
    }

    /** @brief 绑定输入框 id 与业务字符串引用；字符串须在键盘使用期间持续有效。 */
    KeyboardPanelController& bindInput(std::string id, std::string& value, bool multiline = false) {
        for (KeyboardInputBinding& binding : bindings_) {
            if (binding.id == id) {
                binding.value = &value;
                binding.multiline = multiline;
                return *this;
            }
        }
        bindings_.emplace_back(std::move(id), value, multiline);
        return *this;
    }

    /** @brief 替换屏幕键盘面板的尺寸与定位配置。 */
    KeyboardPanelController& config(const KeyboardPanelConfig& value) {
        config_ = value;
        if (config_.hasPosition) {
            frame_.x = config_.x;
            frame_.y = config_.y;
        }
        if (config_.hasWidth) {
            frame_.width = config_.width;
        }
        if (config_.hasHeight) {
            frame_.height = config_.height;
        }
        return *this;
    }

    /** @brief 显示屏幕键盘并采用传入的模式、主题与事件回调。 */
    void show(KeyboardOptions options = {}) {
        appearanceTheme_ = options.theme;
        accent_ = options.accent;
        appearanceInitialized_ = true;
        keyboard_.show(std::move(options));
    }

    /** @brief 隐藏屏幕键盘。 */
    void hide() {
        keyboard_.hide();
    }

    /** @brief 查询键盘面板当前是否显示。 */
    bool visible() const {
        return keyboard_.visible();
    }

    /** @brief 选择当前对象的运行或显示模式。 */
    KeyboardMode mode() const {
        return keyboard_.mode();
    }

    /** @brief 查询键盘面板当前是否使用大写字母布局。 */
    bool uppercase() const {
        return keyboard_.uppercase();
    }

    /** @brief 选择屏幕键盘字符页。 */
    void setMode(KeyboardMode value) {
        keyboard_.setMode(value);
    }

    /** @brief 设置屏幕键盘字母大小写状态。 */
    void setUppercase(bool value) {
        keyboard_.setUppercase(value);
    }

    /** @brief 设置键盘主题与强调色。 */
    void setAppearance(KeyboardTheme theme, core::Color accent = components::theme::defaultPrimary()) {
        appearanceTheme_ = theme;
        accent_ = accent;
        appearanceInitialized_ = true;
        if (keyboard_.visible()) {
            keyboard_.setAppearance(theme, accent);
        }
    }

    /** @brief 由应用声明本帧界面；screen 为当前可用逻辑尺寸。 */
    void compose(core::dsl::Ui& ui, const std::string& id, float screenWidth, float screenHeight) {
        syncFocusedInput(ui);
        if (!keyboard_.visible()) {
            return;
        }

        ensureFrame(screenWidth, screenHeight);
        const KeyboardPanelStyle panelStyle = currentStyle();
        const core::Transition transition = panelTransition();
        const float pad = std::max(0.0f, panelStyle.padding);
        const float handleZone = std::max(24.0f, panelStyle.handleZone);
        const float keyboardWidth = std::max(260.0f, frame_.width - pad * 2.0f);
        const float keyboardHeight = std::max(230.0f, frame_.height - pad - handleZone);
        const float handleScaleX = handlePressed_ ? 0.84f : 1.0f;
        const float handleScaleY = handlePressed_ ? 1.28f : 1.0f;

        ui.stack(id)
            .position(frame_.x, frame_.y)
            .size(frame_.width, frame_.height)
            .zIndex(90)
            .content([&] {
                ui.rect(id + ".panel")
                    .size(frame_.width, frame_.height)
                    .color(panelStyle.panel)
                    .radius(panelStyle.radius)
                    .border(1.0f, panelStyle.border)
                    .shadow(panelStyle.shadow)
                    .transition(transition)
                    .animate(core::AnimProperty::Color | core::AnimProperty::Border | core::AnimProperty::Shadow)
                    .interactive()
                    .preserveFocusOnPress()
                    .cursor(core::CursorShape::Arrow)
                    .build();

                ui.stack(id + ".surface")
                    .position(pad, pad)
                    .size(keyboardWidth, keyboardHeight)
                    .content([&] {
                        keyboard_.compose(ui, id + ".keyboard", keyboardWidth, keyboardHeight);
                    })
                    .build();

                ui.rect(id + ".handle")
                    .position((frame_.width - 96.0f) * 0.5f, frame_.height - 22.0f)
                    .size(96.0f, 6.0f)
                    .color(panelStyle.handle)
                    .radius(4.0f)
                    .scale(handleScaleX, handleScaleY)
                    .transformOrigin(0.5f, 0.5f)
                    .transition(transition)
                    .animate(core::AnimProperty::Color | core::AnimProperty::Transform)
                    .build();

                composeDragHandle(ui, id, screenWidth, screenHeight);
                composeResizeAreas(ui, id, screenWidth, screenHeight, panelStyle);
            })
            .build();
    }

private:
    enum class ResizeEdge {
        Left,
        Right,
        Top,
        TopLeft,
        TopRight
    };

    void syncFocusedInput(core::dsl::Ui& ui) {
        bool anyFocused = false;
        for (std::size_t index = 0; index < bindings_.size(); ++index) {
            const KeyboardInputBinding& binding = bindings_[index];
            if (!ui.isFocused(binding.id + ".hit")) {
                continue;
            }

            anyFocused = true;
            if (suppressedInput_ == binding.id) {
                return;
            }
            activeInput_ = index;
            show(boundOptions());
            return;
        }

        if (!anyFocused) {
            suppressedInput_.clear();
        }
    }

    KeyboardOptions boundOptions() {
        KeyboardOptions options;
        options.mode = keyboard_.visible() ? keyboard_.mode() : KeyboardMode::Letters;
        options.uppercase = keyboard_.visible() ? keyboard_.uppercase() : true;
        options.theme = appearanceInitialized_ ? appearanceTheme_ : KeyboardTheme::Night;
        options.accent = accent_;
        options.onText = [this](const std::string& text) {
            if (KeyboardInputBinding* binding = activeBinding()) {
                binding->value->append(text);
            }
        };
        options.onAction = [this](KeyboardAction action) {
            handleBoundAction(action);
        };
        return options;
    }

    KeyboardInputBinding* activeBinding() {
        if (activeInput_ >= bindings_.size()) {
            return nullptr;
        }
        KeyboardInputBinding& binding = bindings_[activeInput_];
        return binding.value != nullptr ? &binding : nullptr;
    }

    void handleBoundAction(KeyboardAction action) {
        KeyboardInputBinding* binding = activeBinding();
        if (binding == nullptr) {
            return;
        }

        if (action == KeyboardAction::Backspace) {
            eraseLastTextUnit(*binding->value);
        } else if (action == KeyboardAction::Space) {
            binding->value->push_back(' ');
        } else if (action == KeyboardAction::Enter && binding->multiline) {
            binding->value->push_back('\n');
        } else if (action == KeyboardAction::Dismiss) {
            suppressedInput_ = binding->id;
        }
    }

    void ensureFrame(float screenWidth, float screenHeight) {
        const float margin = std::max(0.0f, config_.margin);
        const float maxWidth = std::max(config_.minWidth, screenWidth - margin * 2.0f);
        const float maxHeight = std::max(config_.minHeight, screenHeight - margin * 2.0f);
        if (!initialized_) {
            frame_.width = config_.hasWidth
                ? config_.width
                : std::clamp(screenWidth * 0.56f, std::min(520.0f, maxWidth), std::min(760.0f, maxWidth));
            frame_.height = config_.hasHeight
                ? config_.height
                : std::clamp(screenHeight * 0.36f, std::min(280.0f, maxHeight), std::min(360.0f, maxHeight));
            if (config_.hasPosition) {
                frame_.x = config_.x;
                frame_.y = config_.y;
            } else {
                frame_.x = std::max(margin, (screenWidth - frame_.width) * 0.5f);
                frame_.y = std::max(margin, screenHeight - frame_.height - 28.0f);
            }
            initialized_ = true;
        }
        clampFrame(screenWidth, screenHeight);
    }

    void clampFrame(float screenWidth, float screenHeight) {
        const float margin = std::max(0.0f, config_.margin);
        const float maxWidth = std::max(config_.minWidth, screenWidth - margin * 2.0f);
        const float maxHeight = std::max(config_.minHeight, screenHeight - margin * 2.0f);
        frame_.width = std::clamp(frame_.width, std::min(config_.minWidth, maxWidth), maxWidth);
        frame_.height = std::clamp(frame_.height, std::min(config_.minHeight, maxHeight), maxHeight);
        frame_.x = std::clamp(frame_.x, margin, std::max(margin, screenWidth - frame_.width - margin));
        frame_.y = std::clamp(frame_.y, margin, std::max(margin, screenHeight - frame_.height - margin));
    }

    void moveFrame(float deltaX, float deltaY, float screenWidth, float screenHeight) {
        frame_.x += deltaX;
        frame_.y += deltaY;
        clampFrame(screenWidth, screenHeight);
    }

    void resizeFrame(ResizeEdge edge, float deltaX, float deltaY, float screenWidth, float screenHeight) {
        const float oldRight = frame_.x + frame_.width;
        const float oldBottom = frame_.y + frame_.height;
        if (edge == ResizeEdge::Left || edge == ResizeEdge::TopLeft) {
            frame_.x += deltaX;
            frame_.width -= deltaX;
        }
        if (edge == ResizeEdge::Right || edge == ResizeEdge::TopRight) {
            frame_.width += deltaX;
        }
        if (edge == ResizeEdge::Top || edge == ResizeEdge::TopLeft || edge == ResizeEdge::TopRight) {
            frame_.y += deltaY;
            frame_.height -= deltaY;
        }

        if (frame_.width < config_.minWidth &&
            (edge == ResizeEdge::Left || edge == ResizeEdge::TopLeft)) {
            frame_.x = oldRight - config_.minWidth;
        }
        if (frame_.height < config_.minHeight &&
            (edge == ResizeEdge::Top || edge == ResizeEdge::TopLeft || edge == ResizeEdge::TopRight)) {
            frame_.y = oldBottom - config_.minHeight;
        }
        clampFrame(screenWidth, screenHeight);
    }

    void composeDragHandle(core::dsl::Ui& ui, const std::string& id, float screenWidth, float screenHeight) {
        components::mouseArea(ui, id + ".handle.drag")
            .position((frame_.width - 174.0f) * 0.5f, frame_.height - 36.0f)
            .size(174.0f, 32.0f)
            .radius(16.0f)
            .dragThreshold(0.0f)
            .preserveFocusOnPress()
            .onPress([this](const components::MouseEvent&) {
                handlePressed_ = true;
            })
            .onRelease([this](const components::MouseEvent&) {
                handlePressed_ = false;
            })
            .onDragEnd([this](const components::MouseDragEvent&) {
                handlePressed_ = false;
            })
            .onDrag([this, screenWidth, screenHeight](const components::MouseDragEvent& event) {
                moveFrame(event.deltaX, event.deltaY, screenWidth, screenHeight);
            })
            .build();
    }

    void composeResizeAreas(core::dsl::Ui& ui,
                            const std::string& id,
                            float screenWidth,
                            float screenHeight,
                            const KeyboardPanelStyle& style) {
        constexpr float edge = 10.0f;
        constexpr float corner = 26.0f;
        auto resizeArea = [&](const std::string& suffix,
                              ResizeEdge resizeEdge,
                              float x,
                              float y,
                              float w,
                              float h) {
            components::mouseArea(ui, id + ".resize." + suffix)
                .position(x, y)
                .size(std::max(1.0f, w), std::max(1.0f, h))
                .color({style.resizeHint.r, style.resizeHint.g, style.resizeHint.b, 0.001f})
                .dragThreshold(0.0f)
                .preserveFocusOnPress()
                .onDrag([this, resizeEdge, screenWidth, screenHeight](const components::MouseDragEvent& event) {
                    resizeFrame(resizeEdge, event.deltaX, event.deltaY, screenWidth, screenHeight);
                })
                .build();
        };

        resizeArea("left", ResizeEdge::Left, 0.0f, corner, edge, frame_.height - corner - edge);
        resizeArea("right", ResizeEdge::Right, frame_.width - edge, corner, edge, frame_.height - corner - edge);
        resizeArea("top", ResizeEdge::Top, corner, 0.0f, frame_.width - corner * 2.0f, edge);
        resizeArea("topLeft", ResizeEdge::TopLeft, 0.0f, 0.0f, corner, corner);
        resizeArea("topRight", ResizeEdge::TopRight, frame_.width - corner, 0.0f, corner, corner);
    }

    KeyboardPanelStyle currentStyle() const {
        const KeyboardTheme theme = appearanceInitialized_ ? appearanceTheme_ : KeyboardTheme::Night;
        return theme == KeyboardTheme::Night ? KeyboardPanelStyle::night(accent_) : KeyboardPanelStyle::light(accent_);
    }

    static core::Transition panelTransition() {
        auto transition = core::Transition::make(0.18f, core::Ease::OutCubic);
        transition.animate(core::AnimProperty::Color | core::AnimProperty::TextColor |
                           core::AnimProperty::Border | core::AnimProperty::Shadow |
                           core::AnimProperty::Transform);
        return transition;
    }

    static void eraseLastTextUnit(std::string& value) {
        if (value.empty()) {
            return;
        }
        std::size_t start = value.size() - 1;
        while (start > 0 &&
               (static_cast<unsigned char>(value[start]) & 0xC0) == 0x80) {
            --start;
        }
        value.erase(start);
    }

    KeyboardController keyboard_;
    KeyboardPanelConfig config_;
    KeyboardPanelFrame frame_;
    std::vector<KeyboardInputBinding> bindings_;
    std::size_t activeInput_ = std::numeric_limits<std::size_t>::max();
    std::string suppressedInput_;
    KeyboardTheme appearanceTheme_ = KeyboardTheme::Night;
    core::Color accent_ = components::theme::defaultPrimary();
    bool appearanceInitialized_ = false;
    bool initialized_ = false;
    bool handlePressed_ = false;
};

/** @brief 创建屏幕键盘构建器；文字与功能动作通过回调交给应用。 */
inline KeyboardBuilder keyboard(core::dsl::Ui& ui, const std::string& id) {
    return KeyboardBuilder(ui, id);
}

} // namespace modules::keyboard
