#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "core/dsl.h"
#include "core/render/text.h"
#include "eui/signal.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace components {

/** @brief 复选框的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct CheckboxStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    CheckboxStyle() : CheckboxStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit CheckboxStyle(const theme::ThemeColorTokens& tokens) {
        box = tokens.surface;
        boxHover = tokens.surfaceHover;
        checked = tokens.primary;
        checkedHover = theme::buttonHover(tokens, checked);
        checkedPressed = theme::buttonPressed(tokens, checked);
        boxPressed = theme::buttonPressed(tokens, boxHover);
        border = tokens.border;
        mark = theme::color(1.0f, 1.0f, 1.0f, 1.0f);
        text = tokens.text;
        rowHover = theme::withAlpha(tokens.text, tokens.dark ? 0.06f : 0.05f);
        rowPressed = theme::withAlpha(tokens.text, tokens.dark ? 0.10f : 0.08f);
        radius = tokens.metrics.radius.small;
    }

    /** @brief 复选框默认填充色。 */
    core::Color box;
    /** @brief 复选框悬停填充色。 */
    core::Color boxHover;
    /** @brief 复选框按下填充色。 */
    core::Color boxPressed;
    /** @brief 勾选背景色，RGBA 分量使用 0..1。 */
    core::Color checked;
    /** @brief 勾选后悬停色。 */
    core::Color checkedHover;
    /** @brief 勾选后按下色。 */
    core::Color checkedPressed;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 勾选标记颜色。 */
    core::Color mark;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 整行悬停颜色。 */
    core::Color rowHover;
    /** @brief 整行按下颜色。 */
    core::Color rowPressed;
    /** @brief 圆角逻辑半径。 */
    float radius = 6.0f;
};

/** @brief 复选框声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class CheckboxBuilder : public ComponentLayout<CheckboxBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    CheckboxBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~CheckboxBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    CheckboxBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置当前勾选状态；用户操作通过 onChange 请求新值。 */
    CheckboxBuilder& checked(bool value) { checked_ = value; return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    CheckboxBuilder& bind(eui::Signal<bool>& signal) {
        checked(signal.get());
        onChange_.bind([&signal](bool value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置 UTF-8 显示文本；超出布局框时按文本 overflow 策略处理。 */
    CheckboxBuilder& text(std::string value) { text_ = std::move(value); return *this; }
    /** @brief 设置面向辅助技术的控件名称，避免仅依赖图标或占位符。 */
    CheckboxBuilder& accessibleName(std::string value) { accessibleName_ = std::move(value); return *this; }
    /** @brief 设置禁用状态，阻止该控件的正常用户操作。 */
    CheckboxBuilder& disabled(bool value = true) { disabled_ = value; return *this; }
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    CheckboxBuilder& fontSize(float value) { fontSize_ = std::max(1.0f, value); return *this; }
    /** @brief 设置勾选方框边长，使用逻辑单位。 */
    CheckboxBuilder& boxSize(float value) { boxSize_ = std::max(10.0f, value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    CheckboxBuilder& style(const CheckboxStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    CheckboxBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = CheckboxStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    CheckboxBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    CheckboxBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    CheckboxBuilder& onChange(std::function<void(bool)> callback) { onChange_.observe(std::move(callback)); return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float fontSize = fontSize_ > 0.0f ? fontSize_ : metrics_.typography.control;
        const float boxSize = boxSize_ > 0.0f ? boxSize_ : metrics_.control.indicator;
        const float gap = gap_ > 0.0f ? gap_ : metrics_.spacing.control;
        const float box = std::min(boxSize, height_);
        const float boxY = (height_ - box) * 0.5f;
        const float labelX = box + gap;
        const float horizontalInset = metrics_.spacing.control;
        const float contentX = horizontalInset;
        const float labelWidth = std::max(0.0f, width_ - labelX - horizontalInset);
        const float labelLineHeight = fontSize;
        const float markThickness = std::max(2.0f, box * 0.12f);
        const float markAngleCos = 0.7109f;
        const float markAngleSin = 0.7033f;
        const float markShort = box * 0.28f;
        const float markLong = box * 0.46f;
        const float markHalf = markThickness * 0.5f;
        const float markStartX = box * 0.26f;
        const float markStartY = box * 0.55f;
        const float markCornerX = markStartX + markShort * markAngleCos;
        const float markCornerY = markStartY + markShort * markAngleSin;
        const float markEndX = markCornerX + markLong * markAngleCos;
        const float markEndY = markCornerY - markLong * markAngleSin;
        const core::Vec2 shortNormal{-markAngleSin * markHalf, markAngleCos * markHalf};
        const core::Vec2 longNormal{markAngleSin * markHalf, markAngleCos * markHalf};
        const core::Vec2 outerCorner{markCornerX, markCornerY + markHalf / markAngleCos};
        const core::Vec2 innerCorner{markCornerX, markCornerY - markHalf / markAngleCos};
        const core::Vec2 markStart{markStartX, markStartY};
        const core::Vec2 markEnd{markEndX, markEndY};
        const std::vector<core::Vec2> markShortPoints{
            {markStart.x + shortNormal.x, markStart.y + shortNormal.y},
            outerCorner,
            innerCorner,
            {markStart.x - shortNormal.x, markStart.y - shortNormal.y}
        };
        const std::vector<core::Vec2> markLongPoints{
            outerCorner,
            {markEnd.x + longNormal.x, markEnd.y + longNormal.y},
            {markEnd.x - longNormal.x, markEnd.y - longNormal.y},
            innerCorner
        };
        core::Transition markTransition = transition_;
        markTransition.durationSeconds = 0.12f;
        markTransition.ease = core::Ease::OutCubic;
        const float hitWidth = text_.empty()
            ? box + horizontalInset * 2.0f
            : std::min(width_, labelX + textWidth(text_, fontSize) + horizontalInset * 2.0f);
        const core::Color idle = checked_ ? style_.checked : style_.box;
        const core::Color hover = checked_ ? style_.checkedHover : style_.boxHover;
        const core::Color pressed = checked_ ? style_.checkedPressed : style_.boxPressed;
        const bool nextChecked = !checked_;
        const std::function<void(bool)> onChange = onChange_.callback();

        layoutRoot(ui_.stack(id_))
            .disabled(disabled_)
            .size(width_, height_)
            .content([&] {
                ui_.rect(id_ + ".hit")
                    .accessible(core::AccessibleRole::CheckBox, accessibleName_.empty() ? text_ : accessibleName_)
                    .accessibleChecked(checked_)
                    .size(hitWidth, height_)
                    .states(theme::color(0.0f, 0.0f, 0.0f, 0.0f), style_.rowHover, style_.rowPressed)
                    .radius(std::max(metrics_.radius.small, height_ * 0.20f))
                    .transition(transition_)
                    .onClick([onChange, nextChecked] {
                        if (onChange) {
                            onChange(nextChecked);
                        }
                    })
                    .build();

                ui_.rect(id_ + ".box")
                    .x(contentX)
                    .y(boxY)
                    .size(box, box)
                    .color(idle)
                    .radius(style_.radius)
                    .border(1.5f, checked_ ? style_.checked : style_.border)
                    .transition(transition_)
                    .animate(core::AnimProperty::Color | core::AnimProperty::Border)
                    .build();

                ui_.stack(id_ + ".mark.clip")
                    .x(contentX)
                    .y(boxY)
                    .size(box, box)
                    .clip()
                    .content([&] {
                        ui_.polygon(id_ + ".mark.short")
                            .size(box, box)
                            .points(markShortPoints)
                            .color(style_.mark)
                            .opacity(checked_ ? 1.0f : 0.0f)
                            .transition(markTransition)
                            .animate(core::AnimProperty::Opacity)
                            .build();

                        ui_.polygon(id_ + ".mark.long")
                            .size(box, box)
                            .points(markLongPoints)
                            .color(style_.mark)
                            .opacity(checked_ ? 1.0f : 0.0f)
                            .transition(markTransition)
                            .animate(core::AnimProperty::Opacity)
                            .build();
                    })
                    .build();

                if (!text_.empty()) {
                    ui_.text(id_ + ".label")
                        .x(contentX + labelX)
                        .y(0)
                        .size(labelWidth, height_)
                        .text(text_)
                        .fontSize(fontSize)
                        .lineHeight(labelLineHeight)
                        .color(style_.text)
                        .verticalAlign(core::VerticalAlign::Center)
                        .build();
                }
            })
            .build();
    }

private:
    static float textWidth(const std::string& value, float fontSize) {
        return core::TextPrimitive::measureTextWidth(value, {}, fontSize, 400);
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    CheckboxStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    eui::detail::BoundCallback<bool> onChange_;
    std::string text_;
    std::string accessibleName_;
    bool disabled_ = false;
    bool checked_ = false;
    float width_ = 180.0f;
    float height_ = 30.0f;
    float boxSize_ = 0.0f;
    float gap_ = 0.0f;
    float fontSize_ = 0.0f;
};

/** @brief 创建复选框构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline CheckboxBuilder checkbox(core::dsl::Ui& ui, const std::string& id) {
    return CheckboxBuilder(ui, id);
}

} // namespace components
