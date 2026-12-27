#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "core/dsl.h"
#include "eui/signal.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace components {

/** @brief 分段选择器的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct SegmentedStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    SegmentedStyle() : SegmentedStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit SegmentedStyle(const theme::ThemeColorTokens& tokens) {
        background = tokens.surface;
        hover = tokens.surfaceHover;
        selected = tokens.primary;
        text = tokens.text;
        selectedText = tokens.dark ? theme::color(0.96f, 0.98f, 1.0f, 1.0f) : theme::color(1.0f, 1.0f, 1.0f, 1.0f);
        border = theme::withOpacity(tokens.border, 0.70f);
    }

    /** @brief 背景填充色。 */
    core::Color background;
    /** @brief 悬停状态填充色。 */
    core::Color hover;
    /** @brief 选中背景色，RGBA 分量使用 0..1。 */
    core::Color selected;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 选中项文字色。 */
    core::Color selectedText;
    /** @brief 边框样式或颜色。 */
    core::Color border;
};

/** @brief 分段选择器声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class SegmentedBuilder : public ComponentLayout<SegmentedBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    SegmentedBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~SegmentedBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    SegmentedBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 提供选项或卡片数据；容器内容被保存供本次构建使用。 */
    SegmentedBuilder& items(std::vector<std::string> value) { items_ = std::move(value); return *this; }
    /** @brief 设置当前选项索引；索引以 0 开始。 */
    SegmentedBuilder& selected(int value) { selected_ = value; return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    SegmentedBuilder& bind(eui::Signal<int>& signal) {
        selected(signal.get());
        onChange_.bind([&signal](int value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    SegmentedBuilder& fontSize(float value) { fontSize_ = std::max(1.0f, value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    SegmentedBuilder& style(const SegmentedStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    SegmentedBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = SegmentedStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    SegmentedBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    SegmentedBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    SegmentedBuilder& onChange(std::function<void(int)> callback) { onChange_.observe(std::move(callback)); return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float fontSize = fontSize_ > 0.0f ? fontSize_ : metrics_.typography.body;
        const float radius = radius_ > 0.0f ? radius_ : metrics_.radius.control + metrics_.spacing.hairline;
        const int count = static_cast<int>(items_.size());
        const int selected = count > 0 ? std::clamp(selected_, 0, count - 1) : 0;
        const float segmentWidth = count > 0 ? width_ / static_cast<float>(count) : width_;
        const float innerInset = metrics_.spacing.tiny - metrics_.spacing.hairline;
        const float labelLineHeight = fontSize;
        const std::function<void(int)> onChange = onChange_.callback();

        layoutRoot(ui_.stack(id_))
            .size(width_, height_)
            .clip()
            .content([&] {
                ui_.rect(id_ + ".bg")
                    .size(width_, height_)
                    .color(style_.background)
                    .radius(radius)
                    .border(1.0f, style_.border)
                    .build();

                if (count > 0) {
                    ui_.rect(id_ + ".indicator")
                        .x(segmentWidth * static_cast<float>(selected) + innerInset)
                        .y(innerInset)
                        .size(std::max(0.0f, segmentWidth - innerInset * 2.0f), std::max(0.0f, height_ - innerInset * 2.0f))
                        .color(style_.selected)
                        .radius(std::max(0.0f, radius - metrics_.spacing.micro))
                        .transition(transition_)
                        .animate(core::AnimProperty::Frame | core::AnimProperty::Color)
                        .build();
                }

                for (int index = 0; index < count; ++index) {
                    const float x = static_cast<float>(index) * segmentWidth;
                    const bool active = index == selected;
                    ui_.rect(id_ + ".hit." + std::to_string(index))
                        .accessible(core::AccessibleRole::Tab, items_[index])
                        .accessibleChecked(active)
                        .focusGroup(id_)
                        .x(x)
                        .size(segmentWidth, height_)
                        .states(theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                                theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                                theme::color(0.0f, 0.0f, 0.0f, 0.0f))
                        .radius(radius)
                        .onClick([onChange, index] {
                            if (onChange) {
                                onChange(index);
                            }
                        })
                        .build();

                    ui_.text(id_ + ".label." + std::to_string(index))
                        .x(x)
                        .y(0)
                        .size(segmentWidth, height_)
                        .text(items_[index])
                        .fontSize(fontSize)
                        .lineHeight(labelLineHeight)
                        .color(active ? style_.selectedText : style_.text)
                        .horizontalAlign(core::HorizontalAlign::Center)
                        .verticalAlign(core::VerticalAlign::Center)
                        .transition(transition_)
                        .animate(core::AnimProperty::TextColor)
                        .build();
                }
            })
            .build();
    }

private:
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    std::vector<std::string> items_;
    SegmentedStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.18f, core::Ease::OutCubic);
    eui::detail::BoundCallback<int> onChange_;
    int selected_ = 0;
    float width_ = 300.0f;
    float height_ = 38.0f;
    float fontSize_ = 0.0f;
    float radius_ = 0.0f;
};

/** @brief 创建分段选择器构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline SegmentedBuilder segmented(core::dsl::Ui& ui, const std::string& id) {
    return SegmentedBuilder(ui, id);
}

} // namespace components
