#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "core/dsl.h"
#include "eui/signal.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>

namespace components {

/** @brief 侧栏声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class SidebarBuilder : public ComponentLayout<SidebarBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    SidebarBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~SidebarBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    SidebarBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 指定侧栏展开时的逻辑宽度。 */
    SidebarBuilder& drawerWidth(float value) { drawerWidth_ = std::max(280.0f, value); return *this; }
    /** @brief 设置弹层展开状态；受控用法需保存 onOpenChange 通知的新值。 */
    SidebarBuilder& open(bool value = true) { open_ = value; return *this; }
    /** @brief 双向绑定弹层开关；Signal 必须在回调期间有效。 */
    SidebarBuilder& bindOpen(eui::Signal<bool>& signal) {
        open(signal.get());
        onOpenChange_.bind([&signal](bool value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置窗口或组件标题文本。 */
    SidebarBuilder& title(std::string value) { title_ = std::move(value); return *this; }
    /** @brief 设置侧栏标题上方的辅助标签。 */
    SidebarBuilder& eyebrow(std::string value) { eyebrow_ = std::move(value); return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    SidebarBuilder& theme(const theme::ThemeColorTokens& tokens) { tokens_ = tokens; return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    SidebarBuilder& zIndex(int value) { zIndex_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    SidebarBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }

    /** @brief 绑定弹层展开或关闭通知；受控用法需同步保存新值。 */
    SidebarBuilder& onOpenChange(std::function<void(bool)> callback) {
        onOpenChange_.observe(std::move(callback));
        return *this;
    }

    /** @brief 注册子内容组合函数；捕获的引用须在函数执行时仍有效。 */
    template <typename ComposeFn>
    SidebarBuilder& content(ComposeFn&& compose) {
        content_ = std::forward<ComposeFn>(compose);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const theme::ThemeMetricTokens& metrics = tokens_.metrics;
        const float panelWidth = std::min(drawerWidth_, std::max(metrics.control.compact * 10.0f,
                                                                 width_ - metrics.control.switchHeight));
        const float panelX = std::max(0.0f, width_ - panelWidth);
        const float panelOffset = open_ ? 0.0f : panelWidth + metrics.spacing.compact;
        const float contentWidth = std::max(0.0f, panelWidth - metrics.control.large);
        const float headerHeight = metrics.spacing.overlay * 2.0f + metrics.spacing.compact;
        const float bodyHeight = std::max(0.0f, height_ - headerHeight - metrics.control.large);
        const core::Transition motionTransition = resolveMotionTransition();
        const std::function<void()> requestClose = closeCallback();

        layoutRoot(ui_.stack(id_))
            .accessible(core::AccessibleRole::Dialog, "Sidebar").accessibleHidden(!open_).focusScope(open_)
            .onDismiss(requestClose)
            .size(width_, height_)
            .zIndex(zIndex_)
            .clip()
            .content([&] {
                ui_.rect(id_ + ".scrim")
                    .tabStop(false).preserveFocusOnPress()
                    .size(panelX, height_)
                    .color(transparentColor())
                    .disabled(!open_)
                    .onClick(requestClose)
                    .onScroll([](const core::ScrollEvent&) {})
                    .build();

                ui_.stack(id_ + ".panel")
                    .x(panelX)
                    .size(panelWidth, height_)
                    .translateX(panelOffset)
                    .transition(motionTransition)
                    .animate(core::AnimProperty::Transform)
                    .content([&] {
                        ui_.rect(id_ + ".panel.bg")
                            .size(panelWidth, height_)
                            .color(surfaceColor())
                            .shadow(34.0f, -10.0f, 12.0f, shadowColor())
                            .disabled(!open_)
                            .transition(transition_)
                            .blockPointer()
                            .onScroll([](const core::ScrollEvent&) {})
                            .build();

                        ui_.column(id_ + ".content")
                            .size(panelWidth, height_)
                            .padding(metrics.control.indicator, metrics.control.indicator)
                            .gap(metrics.typography.control)
                            .content([&] {
                                composeHeader(contentWidth, headerHeight, requestClose);

                                ui_.stack(id_ + ".body")
                                    .size(contentWidth, bodyHeight)
                                    .clip()
                                    .content([&] {
                                        if (content_) {
                                            ui_.componentContent(content_, ui_, contentWidth, bodyHeight);
                                        }
                                    })
                                    .build();
                            })
                            .build();
                    })
                    .build();
            })
            .build();
    }

private:
    std::function<void()> closeCallback() const {
        const std::function<void(bool)> onOpenChange = onOpenChange_.callback();
        return [onOpenChange] {
            if (onOpenChange) {
                onOpenChange(false);
            }
        };
    }

    core::Color withOpacity(core::Color color, float opacity) const {
        color.a *= std::clamp(opacity, 0.0f, 1.0f);
        return color;
    }

    core::Color withAlpha(core::Color color, float alpha) const {
        color.a = std::clamp(alpha, 0.0f, 1.0f);
        return color;
    }

    core::Color textColor(float opacity = 1.0f) const {
        return withOpacity(tokens_.text, opacity);
    }

    core::Color surfaceColor() const {
        return tokens_.dark
            ? core::mixColor(tokens_.surface, {0.0f, 0.0f, 0.0f, 1.0f}, 0.14f)
            : tokens_.surface;
    }

    core::Color softSurfaceColor() const {
        return tokens_.dark
            ? core::mixColor(tokens_.surfaceHover, {0.0f, 0.0f, 0.0f, 1.0f}, 0.08f)
            : core::mixColor(tokens_.surface, tokens_.surfaceHover, 0.58f);
    }

    core::Color transparentColor() const {
        return core::Color{0.0f, 0.0f, 0.0f, 0.0f};
    }

    core::Color borderColor(float opacity = 1.0f) const {
        return withOpacity(tokens_.border, opacity);
    }

    core::Color shadowColor() const {
        return tokens_.dark
            ? core::Color{0.0f, 0.0f, 0.0f, 0.34f}
            : core::Color{0.10f, 0.14f, 0.22f, 0.16f};
    }

    core::Transition resolveMotionTransition() const {
        if (!transition_.enabled) {
            return transition_;
        }
        core::Transition value = transition_;
        value.ease = core::Ease::OutExpo;
        value.durationSeconds = std::max(value.durationSeconds, 0.92f);
        return value;
    }

    void composeHeader(float width, float height, const std::function<void()>& requestClose) {
        const theme::ThemeMetricTokens& metrics = tokens_.metrics;
        const float closeSize = metrics.control.segmented + metrics.spacing.micro;
        const float closeX = std::max(0.0f, width - closeSize);
        ui_.stack(id_ + ".header")
            .size(width, height)
            .content([&] {
                ui_.text(id_ + ".eyebrow")
                    .size(std::max(0.0f, width - closeSize - metrics.spacing.content), metrics.control.indicator)
                    .text(eyebrow_)
                    .fontSize(metrics.typography.option)
                    .lineHeight(metrics.typography.option + metrics.typography.lineGapRelaxed)
                    .fontWeight(800)
                    .color(withAlpha(tokens_.primary, 0.90f))
                    .build();

                ui_.text(id_ + ".title")
                    .y(metrics.control.control)
                    .size(width, metrics.control.control + metrics.spacing.content)
                    .text(title_)
                    .fontSize(metrics.typography.hero)
                    .lineHeight(metrics.typography.hero + metrics.typography.lineGapWide)
                    .fontWeight(820)
                    .color(textColor())
                    .build();

                ui_.stack(id_ + ".close")
                    .x(closeX)
                    .size(closeSize, closeSize)
                    .content([&] {
                        ui_.rect(id_ + ".close.hit")
                            .accessible(core::AccessibleRole::Button, "Close sidebar")
                            .size(closeSize, closeSize)
                            .states({0.0f, 0.0f, 0.0f, 0.0f}, softSurfaceColor(), tokens_.surfaceActive)
                            .radius(metrics.radius.popup)
                            .disabled(!open_)
                            .transition(transition_)
                            .onClick(requestClose)
                            .build();

                        ui_.text(id_ + ".close.icon")
                            .size(closeSize, closeSize)
                            .icon(0xF00D)
                            .fontSize(metrics.typography.heading)
                            .lineHeight(metrics.typography.heading + metrics.typography.lineGap)
                            .color(textColor())
                            .horizontalAlign(core::HorizontalAlign::Center)
                            .verticalAlign(core::VerticalAlign::Center)
                            .build();
                    })
                    .build();
            })
            .build();
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    std::string title_ = "Workshop";
    std::string eyebrow_ = "WORKSHOP";
    theme::ThemeColorTokens tokens_ = theme::dark();
    core::Transition transition_ = core::Transition::make(0.24f, core::Ease::OutCubic);
    eui::detail::BoundCallback<bool> onOpenChange_;
    std::function<void(core::dsl::Ui&, float, float)> content_;
    float width_ = 960.0f;
    float height_ = 640.0f;
    float drawerWidth_ = 420.0f;
    int zIndex_ = 60;
    bool open_ = false;
};

/** @brief 创建侧栏构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline SidebarBuilder sidebar(core::dsl::Ui& ui, const std::string& id) {
    return SidebarBuilder(ui, id);
}

} // namespace components
