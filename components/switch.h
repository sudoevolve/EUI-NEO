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

namespace components {

/** @brief 开关的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct SwitchStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    SwitchStyle() : SwitchStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit SwitchStyle(const theme::ThemeColorTokens& tokens) {
        off = core::mixColor(tokens.surfaceHover, tokens.surfaceActive, 0.30f);
        on = tokens.primary;
        knob = core::mixColor(tokens.surface, theme::color(1.0f, 1.0f, 1.0f, 1.0f), 0.75f);
        text = tokens.text;
        rowHover = theme::withAlpha(tokens.text, tokens.dark ? 0.06f : 0.05f);
        rowPressed = theme::withAlpha(tokens.text, tokens.dark ? 0.10f : 0.08f);
    }

    /** @brief 关闭状态轨道色。 */
    core::Color off;
    /** @brief 开启状态轨道色。 */
    core::Color on;
    /** @brief 旋钮或滑块颜色。 */
    core::Color knob;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 整行悬停颜色。 */
    core::Color rowHover;
    /** @brief 整行按下颜色。 */
    core::Color rowPressed;
};

/** @brief 开关声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class SwitchBuilder : public ComponentLayout<SwitchBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    SwitchBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~SwitchBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    SwitchBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置当前勾选状态；用户操作通过 onChange 请求新值。 */
    SwitchBuilder& checked(bool value) { checked_ = value; return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    SwitchBuilder& bind(eui::Signal<bool>& signal) {
        checked(signal.get());
        onChange_.bind([&signal](bool value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置 UTF-8 显示文本；超出布局框时按文本 overflow 策略处理。 */
    SwitchBuilder& text(std::string value) { label_ = std::move(value); return *this; }
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    SwitchBuilder& fontSize(float value) { fontSize_ = std::max(1.0f, value); return *this; }
    /** @brief 设置开关轨道的逻辑宽高。 */
    SwitchBuilder& trackSize(float width, float height) {
        trackWidth_ = std::max(20.0f, width);
        trackHeight_ = std::max(12.0f, height);
        return *this;
    }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    SwitchBuilder& style(const SwitchStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    SwitchBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = SwitchStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    SwitchBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    SwitchBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    SwitchBuilder& onChange(std::function<void(bool)> callback) { onChange_.observe(std::move(callback)); return *this; }
    /** @brief 设置面向辅助技术的控件名称，避免仅依赖图标或占位符。 */
    SwitchBuilder& accessibleName(std::string value) { accessibleName_ = std::move(value); return *this; }
    /** @brief 设置禁用状态，阻止该控件的正常用户操作。 */
    SwitchBuilder& disabled(bool value = true) { disabled_ = value; return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float fontSize = fontSize_ > 0.0f ? fontSize_ : metrics_.typography.control;
        const float gap = gap_ > 0.0f ? gap_ : metrics_.spacing.control;
        const float trackWidth = trackWidth_ > 0.0f ? trackWidth_ : metrics_.control.switchWidth;
        const float trackHeight = trackHeight_ > 0.0f ? trackHeight_ : metrics_.control.switchHeight;
        const float trackY = (height_ - trackHeight) * 0.5f;
        const float margin = std::max(metrics_.spacing.micro, trackHeight * 0.125f);
        const float knobSize = std::max(0.0f, trackHeight - margin * 2.0f);
        const float knobTravel = std::max(0.0f, trackWidth - margin * 2.0f - knobSize);
        const float knobX = margin + (checked_ ? knobTravel : 0.0f);
        const float labelX = trackWidth + gap;
        const float horizontalInset = metrics_.spacing.control;
        const float contentX = horizontalInset;
        const float labelWidth = std::max(0.0f, width_ - labelX - horizontalInset);
        const float labelLineHeight = fontSize;
        const float hitWidth = label_.empty()
            ? trackWidth + horizontalInset * 2.0f
            : std::min(width_, labelX + textWidth(label_, fontSize) + horizontalInset * 2.0f);
        const bool nextChecked = !checked_;
        const std::function<void(bool)> onChange = onChange_.callback();

        layoutRoot(ui_.stack(id_))
            .disabled(disabled_)
            .size(width_, height_)
            .content([&] {
                ui_.rect(id_ + ".hit")
                    .accessible(core::AccessibleRole::Switch, accessibleName_.empty() ? label_ : accessibleName_)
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

                ui_.rect(id_ + ".track")
                    .x(contentX)
                    .y(trackY)
                    .size(trackWidth, trackHeight)
                    .color(checked_ ? style_.on : style_.off)
                    .radius(trackHeight * 0.5f)
                    .transition(transition_)
                    .animate(core::AnimProperty::Color)
                    .build();

                ui_.rect(id_ + ".knob")
                    .x(contentX + knobX)
                    .y(trackY + margin)
                    .size(knobSize, knobSize)
                    .color(style_.knob)
                    .radius(knobSize * 0.5f)
                    .transition(transition_)
                    .animate(core::AnimProperty::Frame | core::AnimProperty::Color)
                    .build();

                if (!label_.empty()) {
                    ui_.text(id_ + ".label")
                        .x(contentX + labelX)
                        .y(0)
                        .size(labelWidth, height_)
                        .text(label_)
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
    std::string accessibleName_;
    bool disabled_ = false;
    SwitchStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.18f, core::Ease::OutCubic);
    eui::detail::BoundCallback<bool> onChange_;
    std::string label_;
    bool checked_ = false;
    float width_ = 180.0f;
    float height_ = 32.0f;
    float trackWidth_ = 0.0f;
    float trackHeight_ = 0.0f;
    float gap_ = 0.0f;
    float fontSize_ = 0.0f;
};

/** @brief 创建开关构建器；受控状态通过 checked 或 bind 提供。 */
inline SwitchBuilder toggleSwitch(core::dsl::Ui& ui, const std::string& id) {
    return SwitchBuilder(ui, id);
}

} // namespace components
