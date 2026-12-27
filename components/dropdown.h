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

/** @brief 下拉框的内部展开状态；受控模式由调用方覆盖。 */
struct DropdownOpenState {
    /** @brief 是否已经应用过初始状态。 */
    bool initialized = false;
    /** @brief 当前是否展开。 */
    bool open = false;
};

/** @brief 下拉选择器的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct DropdownStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    DropdownStyle() : DropdownStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit DropdownStyle(const theme::ThemeColorTokens& tokens) {
        field = tokens.surface;
        fieldHover = tokens.surfaceHover;
        fieldPressed = tokens.surfaceActive;
        popup = tokens.dark
            ? core::mixColor(tokens.surface, theme::color(0.0f, 0.0f, 0.0f), 0.12f)
            : tokens.surface;
        optionHover = tokens.surfaceHover;
        optionPressed = tokens.surfaceActive;
        selected = theme::withAlpha(tokens.primary, tokens.dark ? 0.24f : 0.14f);
        text = tokens.text;
        mutedText = theme::withOpacity(tokens.text, 0.60f);
        accent = tokens.primary;
        border = theme::withOpacity(tokens.border, 0.78f);
        shadow = theme::popupShadow(tokens);
        radius = tokens.metrics.radius.card;
    }

    /** @brief 字段背景色。 */
    core::Color field;
    /** @brief 字段悬停色。 */
    core::Color fieldHover;
    /** @brief 字段按下色。 */
    core::Color fieldPressed;
    /** @brief 弹出面板背景色。 */
    core::Color popup;
    /** @brief 选项悬停色。 */
    core::Color optionHover;
    /** @brief 选项按下色。 */
    core::Color optionPressed;
    /** @brief 选中背景色，RGBA 分量使用 0..1。 */
    core::Color selected;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 次要文本颜色。 */
    core::Color mutedText;
    /** @brief 强调色。 */
    core::Color accent;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 圆角逻辑半径。 */
    float radius = 12.0f;
};

/** @brief 下拉选择器声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class DropdownBuilder : public ComponentLayout<DropdownBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    DropdownBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~DropdownBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    DropdownBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 提供选项或卡片数据；容器内容被保存供本次构建使用。 */
    DropdownBuilder& items(std::vector<std::string> value) { items_ = std::move(value); return *this; }
    /** @brief 设置当前选项索引；索引以 0 开始。 */
    DropdownBuilder& selected(int value) { selected_ = value; return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    DropdownBuilder& bind(eui::Signal<int>& signal) {
        selected(signal.get());
        onChange_.bind([&signal](int value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置内容为空或尚未选择时显示的提示文本。 */
    DropdownBuilder& placeholder(const std::string& value) { placeholder_ = value; return *this; }
    /** @brief 设置非受控模式的初始展开状态；持续控制请使用 bindOpen/onOpenChange。 */
    DropdownBuilder& open(bool value = true) { open_ = value; return *this; }
    /** @brief open 的显式初始状态别名；已有内部状态不会被后续 compose 覆盖。 */
    DropdownBuilder& defaultOpen(bool value = true) { return open(value); }
    /** @brief 双向绑定弹层开关；Signal 必须在回调期间有效。 */
    DropdownBuilder& bindOpen(eui::Signal<bool>& signal) {
        open(signal.get());
        onOpenChange_.bind([&signal](bool value) { signal.set(value); });
        return *this;
    }
    /** @brief 让下拉列表向字段上方展开。 */
    DropdownBuilder& openUp(bool value = true) { openUp_ = value; return *this; }
    /** @brief 指定弹出选项行的逻辑高度。 */
    DropdownBuilder& itemHeight(float value) { itemHeight_ = std::max(1.0f, value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    DropdownBuilder& style(const DropdownStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    DropdownBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = DropdownStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    DropdownBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    DropdownBuilder& zIndex(int value) { zIndex_ = value; return *this; }
    /** @brief 展开时提升弹层所在子树，避免后声明的表单控件绘制在菜单上。 */
    DropdownBuilder& popupZIndex(int value) { popupZIndex_ = value; return *this; }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    DropdownBuilder& onChange(std::function<void(int)> callback) { onChange_.observe(std::move(callback)); return *this; }
    /** @brief 设置面向辅助技术的控件名称，避免仅依赖图标或占位符。 */
    DropdownBuilder& accessibleName(std::string value) { accessibleName_ = std::move(value); return *this; }
    /** @brief 设置禁用状态，阻止该控件的正常用户操作。 */
    DropdownBuilder& disabled(bool value = true) { disabled_ = value; return *this; }
    /** @brief 绑定弹层展开或关闭通知；受控用法需同步保存新值。 */
    DropdownBuilder& onOpenChange(std::function<void(bool)> callback) { onOpenChange_.observe(std::move(callback)); return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        DropdownOpenState* retainedOpen = nullptr;
        if (!onOpenChange_) {
            retainedOpen = &ui_.state<DropdownOpenState>(id_ + ".open");
            if (!retainedOpen->initialized) {
                retainedOpen->open = open_;
                retainedOpen->initialized = true;
            }
            open_ = retainedOpen->open;
        }
        const int count = static_cast<int>(items_.size());
        const int selected = count > 0 ? std::clamp(selected_, 0, count - 1) : -1;
        const std::string label = selected >= 0 ? items_[selected] : placeholder_;
        const float height = height_ >= 0.0f ? height_ : metrics_.control.control;
        const float itemHeight = itemHeight_ > 0.0f
            ? std::max(metrics_.control.switchHeight, itemHeight_)
            : metrics_.control.menuItem;
        const float popupGap = metrics_.spacing.compact;
        const float popupPadding = metrics_.spacing.small;
        const float popupHeight = itemHeight * static_cast<float>(std::max(1, count)) + popupPadding * 2.0f;
        const float visible = open_ ? 1.0f : 0.0f;
        const float popupOffsetY = open_ ? 0.0f : (openUp_ ? 6.0f : -6.0f);
        const float popupScale = open_ ? 1.0f : 0.96f;
        const float popupY = openUp_ ? -(popupHeight + popupGap) : height + popupGap;
        const std::function<void(int)> onChange = onChange_.callback();
        const std::function<void(bool)> onOpenChange = onOpenChange_.callback();
        const std::function<void()> requestClose = [onOpenChange, retainedOpen] {
            if (onOpenChange) onOpenChange(false);
            else if (retainedOpen) retainedOpen->open = false;
        };

        layoutRoot(ui_.stack(id_))
            .disabled(disabled_)
            .focusScope(open_)
            .onDismiss(requestClose)
            .onOutsidePress(open_ ? requestClose : std::function<void()>{})
            .size(width_, height)
            .zIndex(zIndex_)
            .content([&] {
                ui_.rect(id_ + ".field")
                    .accessible(core::AccessibleRole::ComboBox, accessibleName_.empty() ? placeholder_ : accessibleName_, label)
                    .accessibleExpanded(open_)
                    .onKeyEvent([onChange, onOpenChange, retainedOpen, selected, count, open = open_](const core::KeyEvent& key) {
                        if (!key.isDown()) return false;
                        if (key.key == core::InputKey::Escape || key.key == core::InputKey::Enter || key.key == core::InputKey::Space) {
                            const bool next = key.key == core::InputKey::Escape ? false : !open;
                            if (onOpenChange) onOpenChange(next);
                            else if (retainedOpen) retainedOpen->open = next;
                            return true;
                        }
                        int next = selected;
                        if (key.key == core::InputKey::Down) ++next;
                        else if (key.key == core::InputKey::Up) --next;
                        else if (key.key == core::InputKey::Home) next = 0;
                        else if (key.key == core::InputKey::End) next = count - 1;
                        else return false;
                        if (count > 0 && onChange) onChange(std::clamp(next, 0, count - 1));
                        return true;
                    })
                    .size(width_, height)
                    .states(style_.field, style_.fieldHover, style_.fieldPressed)
                    .radius(style_.radius)
                    .border(metrics_.spacing.hairline, style_.border)
                    .transition(transition_)
                    .onClick([onOpenChange, retainedOpen, open = open_] {
                        if (onOpenChange) {
                            onOpenChange(!open);
                        } else if (retainedOpen != nullptr) {
                            retainedOpen->open = !open;
                        }
                    })
                    .build();

                ui_.text(id_ + ".label")
                    .x(metrics_.spacing.content + metrics_.spacing.micro)
                    .size(std::max(0.0f, width_ - metrics_.spacing.overlay), height)
                    .text(label)
                    .maxLines(1).overflow(core::overflow::Ellipsis)
                    .fontSize(metrics_.typography.body)
                    .lineHeight(metrics_.typography.body + metrics_.typography.lineGap)
                    .color(selected >= 0 ? style_.text : style_.mutedText)
                    .verticalAlign(core::VerticalAlign::Center)
                    .build();

                ui_.text(id_ + ".chevron")
                    .x(std::max(0.0f, width_ - metrics_.control.menuItem))
                    .size(metrics_.spacing.large, height)
                    .icon(open_ ? 0xF077 : 0xF078)
                    .fontSize(metrics_.typography.hint)
                    .lineHeight(metrics_.typography.hint + metrics_.typography.lineGapRelaxed)
                    .color(style_.accent)
                    .horizontalAlign(core::HorizontalAlign::Center)
                    .verticalAlign(core::VerticalAlign::Center)
                    .transition(transition_)
                    .animate(core::AnimProperty::TextColor)
                    .build();

                ui_.stack(id_ + ".popup")
                    .ignoreLayout()
                    .zIndex(open_ ? popupZIndex_ : 0)
                    .accessibleHidden(!open_)
                    .y(popupY)
                    .size(width_, popupHeight)
                    .opacity(visible)
                    .translateY(popupOffsetY)
                    .scale(popupScale)
                    .transformOrigin(0.5f, openUp_ ? 1.0f : 0.0f)
                    .transition(transition_)
                    .animate(core::AnimProperty::Opacity | core::AnimProperty::Transform)
                    .content([&] {
                        ui_.rect(id_ + ".popup.bg")
                            .size(width_, popupHeight)
                            .color(style_.popup)
                            .radius(style_.radius)
                            .border(metrics_.spacing.hairline, style_.border)
                            .shadow(style_.shadow)
                            .build();

                        ui_.rect(id_ + ".popup.hit")
                            .size(width_, popupHeight)
                            .states(theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                                    theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                                    theme::color(0.0f, 0.0f, 0.0f, 0.0f))
                            .disabled(!open_)
                            .blockPointer()
                            .build();

                        for (int index = 0; index < count; ++index) {
                            const bool active = index == selected;
                            const float itemY = popupPadding + static_cast<float>(index) * itemHeight;
                            ui_.rect(id_ + ".item." + std::to_string(index))
                                .accessible(core::AccessibleRole::ListItem, items_[index])
                                .accessibleChecked(active)
                                .x(popupPadding)
                                .y(itemY)
                                .size(std::max(0.0f, width_ - popupPadding * 2.0f), itemHeight)
                                .states(theme::color(0.0f, 0.0f, 0.0f, 0.0f), style_.optionHover, style_.optionPressed)
                                .radius(std::max(metrics_.radius.tiny, style_.radius - metrics_.radius.tiny))
                                .instantStates()
                                .disabled(!open_)
                                .onClick([onChange, onOpenChange, retainedOpen, index] {
                                    if (onChange) {
                                        onChange(index);
                                    }
                                    if (onOpenChange) {
                                        onOpenChange(false);
                                    } else if (retainedOpen != nullptr) {
                                        retainedOpen->open = false;
                                    }
                                })
                                .build();

                            ui_.text(id_ + ".item.label." + std::to_string(index))
                                .x(popupPadding + metrics_.spacing.content)
                                .y(itemY)
                                .size(std::max(0.0f, width_ - popupPadding * 2.0f - metrics_.spacing.panel),
                                      itemHeight)
                                .text(items_[index])
                                .maxLines(1).overflow(core::overflow::Ellipsis)
                                .fontSize(metrics_.typography.option)
                                .lineHeight(metrics_.typography.option + metrics_.typography.lineGapTight)
                                .verticalAlign(core::VerticalAlign::Center)
                                .color(active ? style_.accent : style_.text)
                                .transition(transition_)
                                .animate(core::AnimProperty::TextColor)
                                .build();
                        }
                    })
                    .build();
            })
            .build();
    }

private:
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    std::string accessibleName_;
    bool disabled_ = false;
    std::vector<std::string> items_;
    DropdownStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    eui::detail::BoundCallback<int> onChange_;
    eui::detail::BoundCallback<bool> onOpenChange_;
    std::string placeholder_ = "Select";
    int selected_ = -1;
    bool open_ = false;
    bool openUp_ = false;
    float width_ = 260.0f;
    float height_ = -1.0f;
    float itemHeight_ = 0.0f;
    int zIndex_ = layer::Content;
    int popupZIndex_ = layer::Popup;
};

/** @brief 创建下拉选择器构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline DropdownBuilder dropdown(core::dsl::Ui& ui, const std::string& id) {
    return DropdownBuilder(ui, id);
}

} // namespace components
