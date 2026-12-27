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

/** @brief 标签页导航的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct TabsStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    TabsStyle() : TabsStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit TabsStyle(const theme::ThemeColorTokens& tokens) {
        text = theme::withOpacity(tokens.text, 0.66f);
        hover = tokens.surfaceHover;
        selectedText = tokens.primary;
        indicator = tokens.primary;
        border = theme::withOpacity(tokens.border, 0.70f);
    }

    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 悬停状态填充色。 */
    core::Color hover;
    /** @brief 选中项文字色。 */
    core::Color selectedText;
    /** @brief 未激活指示器颜色。 */
    core::Color indicator;
    /** @brief 边框样式或颜色。 */
    core::Color border;
};

/** @brief 标签页导航声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class TabsBuilder : public ComponentLayout<TabsBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    TabsBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~TabsBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    TabsBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 提供选项或卡片数据；容器内容被保存供本次构建使用。 */
    TabsBuilder& items(std::vector<std::string> value) { items_ = std::move(value); return *this; }
    /** @brief 设置当前选项索引；索引以 0 开始。 */
    TabsBuilder& selected(int value) { selected_ = value; return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    TabsBuilder& bind(eui::Signal<int>& signal) {
        selected(signal.get());
        onChange_.bind([&signal](int value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    TabsBuilder& fontSize(float value) { fontSize_ = std::max(1.0f, value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    TabsBuilder& style(const TabsStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    TabsBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = TabsStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    TabsBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    TabsBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    TabsBuilder& onChange(std::function<void(int)> callback) { onChange_.observe(std::move(callback)); return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float fontSize = fontSize_ > 0.0f ? fontSize_ : metrics_.typography.input;
        const int count = static_cast<int>(items_.size());
        const int selected = count > 0 ? std::clamp(selected_, 0, count - 1) : 0;
        const float tabWidth = count > 0 ? width_ / static_cast<float>(count) : width_;
        const float labelLineHeight = fontSize;
        const std::function<void(int)> onChange = onChange_.callback();

        layoutRoot(ui_.stack(id_))
            .size(width_, height_)
            .content([&] {
                ui_.rect(id_ + ".line")
                    .y(std::max(0.0f, height_ - 1.0f))
                    .size(width_, 1.0f)
                    .color(style_.border)
                    .build();

                for (int index = 0; index < count; ++index) {
                    const float x = static_cast<float>(index) * tabWidth;
                    const bool active = index == selected;
                    ui_.rect(id_ + ".hit." + std::to_string(index))
                        .accessible(core::AccessibleRole::Tab, items_[index])
                        .accessibleChecked(active)
                        .focusGroup(id_)
                        .x(x)
                        .size(tabWidth, height_)
                        .states(theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                                theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                                theme::color(0.0f, 0.0f, 0.0f, 0.0f))
                        .radius(metrics_.radius.control)
                        .onClick([onChange, index] {
                            if (onChange) {
                                onChange(index);
                            }
                        })
                        .build();

                    ui_.text(id_ + ".label." + std::to_string(index))
                        .x(x)
                        .y(0)
                        .size(tabWidth, height_)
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

                if (count > 0) {
                    ui_.rect(id_ + ".indicator")
                        .x(tabWidth * static_cast<float>(selected) + metrics_.spacing.control)
                        .y(std::max(0.0f, height_ - (metrics_.spacing.tiny - metrics_.spacing.hairline)))
                        .size(std::max(0.0f, tabWidth - metrics_.spacing.large),
                              metrics_.spacing.tiny - metrics_.spacing.hairline)
                        .color(style_.indicator)
                        .radius((metrics_.spacing.tiny - metrics_.spacing.hairline) * 0.5f)
                        .transition(transition_)
                        .animate(core::AnimProperty::Frame | core::AnimProperty::Color)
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
    TabsStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    eui::detail::BoundCallback<int> onChange_;
    int selected_ = 0;
    float width_ = 360.0f;
    float height_ = 42.0f;
    float fontSize_ = 0.0f;
};

/** @brief 创建标签页导航构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline TabsBuilder tabs(core::dsl::Ui& ui, const std::string& id) {
    return TabsBuilder(ui, id);
}

} // namespace components
