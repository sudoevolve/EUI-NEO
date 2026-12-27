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

/** @brief 单选框的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct RadioStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    RadioStyle() : RadioStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit RadioStyle(const theme::ThemeColorTokens& tokens) {
        outer = tokens.surface;
        outerHover = tokens.surfaceHover;
        selected = tokens.primary;
        border = tokens.border;
        text = tokens.text;
        rowHover = theme::withAlpha(tokens.text, tokens.dark ? 0.06f : 0.05f);
        rowPressed = theme::withAlpha(tokens.text, tokens.dark ? 0.10f : 0.08f);
    }

    /** @brief 单选框外圈色。 */
    core::Color outer;
    /** @brief 单选框外圈悬停色。 */
    core::Color outerHover;
    /** @brief 选中背景色，RGBA 分量使用 0..1。 */
    core::Color selected;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 整行悬停颜色。 */
    core::Color rowHover;
    /** @brief 整行按下颜色。 */
    core::Color rowPressed;
};

/** @brief 单选框声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class RadioBuilder : public ComponentLayout<RadioBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    RadioBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~RadioBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    RadioBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置单选项是否选中；点击通过 onChange 通知页面。 */
    RadioBuilder& selected(bool value) { selected_ = value; return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    RadioBuilder& bind(eui::Signal<bool>& signal) {
        selected(signal.get());
        onChange_.bind([&signal](bool value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置 UTF-8 显示文本；超出布局框时按文本 overflow 策略处理。 */
    RadioBuilder& text(std::string value) { text_ = std::move(value); return *this; }
    /** @brief 设置面向辅助技术的控件名称，避免仅依赖图标或占位符。 */
    RadioBuilder& accessibleName(std::string value) { accessibleName_ = std::move(value); return *this; }
    /** @brief 设置禁用状态，阻止该控件的正常用户操作。 */
    RadioBuilder& disabled(bool value = true) { disabled_ = value; return *this; }
    /** @brief 同组单选项使用方向键移动并选中。 */
    RadioBuilder& group(std::string value) { group_ = std::move(value); return *this; }
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    RadioBuilder& fontSize(float value) { fontSize_ = std::max(1.0f, value); return *this; }
    /** @brief 设置单选圆点直径，使用逻辑单位。 */
    RadioBuilder& dotSize(float value) { dotSize_ = std::max(10.0f, value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    RadioBuilder& style(const RadioStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    RadioBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = RadioStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    RadioBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    RadioBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    RadioBuilder& onChange(std::function<void(bool)> callback) { onChange_.observe(std::move(callback)); return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float fontSize = fontSize_ > 0.0f ? fontSize_ : metrics_.typography.control;
        const float dotSize = dotSize_ > 0.0f ? dotSize_ : metrics_.control.indicator;
        const float gap = gap_ > 0.0f ? gap_ : metrics_.spacing.control;
        const float outer = std::min(dotSize, height_);
        const float inner = outer * 0.48f;
        const float visibleInner = selected_ ? inner : 0.0f;
        const float outerY = (height_ - outer) * 0.5f;
        const float innerOffset = (outer - visibleInner) * 0.5f;
        const float labelX = outer + gap;
        const float horizontalInset = metrics_.spacing.control;
        const float contentX = horizontalInset;
        const float labelWidth = std::max(0.0f, width_ - labelX - horizontalInset);
        const float labelLineHeight = fontSize;
        const float hitWidth = text_.empty()
            ? outer + horizontalInset * 2.0f
            : std::min(width_, labelX + textWidth(text_, fontSize) + horizontalInset * 2.0f);
        core::Transition dotTransition = transition_;
        dotTransition.durationSeconds = selected_ ? 0.16f : 0.10f;
        dotTransition.ease = core::Ease::OutCubic;
        const std::function<void(bool)> onChange = onChange_.callback();

        layoutRoot(ui_.stack(id_))
            .disabled(disabled_)
            .size(width_, height_)
            .content([&] {
                ui_.rect(id_ + ".hit")
                    .accessible(core::AccessibleRole::Radio, accessibleName_.empty() ? text_ : accessibleName_)
                    .focusGroup(group_)
                    .accessibleChecked(selected_)
                    .size(hitWidth, height_)
                    .states(theme::color(0.0f, 0.0f, 0.0f, 0.0f), style_.rowHover, style_.rowPressed)
                    .radius(std::max(metrics_.radius.small, height_ * 0.20f))
                    .transition(transition_)
                    .onClick([onChange] {
                        if (onChange) {
                            onChange(true);
                        }
                    })
                    .build();

                ui_.rect(id_ + ".outer")
                    .x(contentX)
                    .y(outerY)
                    .size(outer, outer)
                    .color(selected_ ? theme::withAlpha(style_.selected, 0.18f) : style_.outer)
                    .radius(outer * 0.5f)
                    .border(1.5f, selected_ ? style_.selected : style_.border)
                    .transition(transition_)
                    .animate(core::AnimProperty::Color | core::AnimProperty::Border)
                    .build();

                ui_.rect(id_ + ".inner")
                    .x(contentX + innerOffset)
                    .y(outerY + innerOffset)
                    .size(visibleInner, visibleInner)
                    .color(style_.selected)
                    .radius(visibleInner * 0.5f)
                    .opacity(selected_ ? 1.0f : 0.0f)
                    .transition(dotTransition)
                    .animate(core::AnimProperty::Frame | core::AnimProperty::Radius | core::AnimProperty::Opacity)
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
    RadioStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    eui::detail::BoundCallback<bool> onChange_;
    std::string text_;
    std::string accessibleName_;
    std::string group_;
    bool disabled_ = false;
    bool selected_ = false;
    float width_ = 180.0f;
    float height_ = 30.0f;
    float dotSize_ = 0.0f;
    float gap_ = 0.0f;
    float fontSize_ = 0.0f;
};

/** @brief 创建单选框构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline RadioBuilder radio(core::dsl::Ui& ui, const std::string& id) {
    return RadioBuilder(ui, id);
}

} // namespace components
