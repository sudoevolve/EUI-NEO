#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "core/dsl.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>

namespace components {

/** @brief 按钮的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct ButtonStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    ButtonStyle() : ButtonStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit ButtonStyle(const theme::ThemeColorTokens& tokens, bool primary = true) {
        const core::Color base = primary ? tokens.primary : tokens.surface;
        normal = base;
        hover = theme::buttonHover(tokens, base);
        pressed = theme::buttonPressed(tokens, base);
        text = primary || tokens.dark ? core::Color{0.94f, 0.97f, 1.0f, 1.0f} : tokens.text;
        icon = text;
        border = theme::buttonBorder(tokens, primary);
        shadow = theme::buttonShadow(tokens);
        radius = tokens.metrics.radius.overlay;
    }

    /** @brief 正常状态填充颜色。 */
    core::Color normal;
    /** @brief 悬停状态填充色。 */
    core::Color hover;
    /** @brief 按下状态填充色。 */
    core::Color pressed;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 图标颜色，RGBA 分量使用 0..1。 */
    core::Color icon;
    /** @brief 边框样式或颜色。 */
    core::Border border;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 圆角逻辑半径。 */
    float radius = 16.0f;
    /** @brief 不透明度，0 为透明、1 为不透明。 */
    float opacity = 1.0f;
    /** @brief 按压时的视觉缩放系数。 */
    float pressScale = 0.965f;
};

/** @brief 按钮声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class ButtonBuilder : public ComponentLayout<ButtonBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    ButtonBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~ButtonBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    ButtonBuilder& x(float value) { x_ = value; hasX_ = true; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    ButtonBuilder& y(float value) { y_ = value; hasY_ = true; return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    ButtonBuilder& position(float xValue, float yValue) { return x(xValue).y(yValue); }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    ButtonBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置缩放系数；1 表示原尺寸。 */
    ButtonBuilder& scale(float value) { scale_ = value; return *this; }
    /** @brief 设置 UTF-8 显示文本；超出布局框时按文本 overflow 策略处理。 */
    ButtonBuilder& text(const std::string& value) { text_ = value; return *this; }
    /** @brief 用 Unicode 码点设置图标，并使用已配置的图标字体。 */
    ButtonBuilder& icon(unsigned int codepoint) { icon_ = core::dsl::utf8(codepoint); return *this; }
    /** @brief 用 UTF-8 字符串设置图标字形，并使用已配置的图标字体。 */
    ButtonBuilder& icon(const std::string& value) { icon_ = value; return *this; }
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    ButtonBuilder& fontSize(float value) { fontSize_ = value; return *this; }
    /** @brief 设置图标逻辑字号，与标签字号独立。 */
    ButtonBuilder& iconSize(float value) { iconSize_ = value; return *this; }
    /** @brief 设置面向辅助技术的控件名称，避免仅依赖图标或占位符。 */
    ButtonBuilder& accessibleName(std::string value) { accessibleName_ = std::move(value); return *this; }
    /** @brief 覆盖标签文本颜色，不改变背景样式。 */
    ButtonBuilder& textColor(const core::Color& value) { style_.text = value; return *this; }
    /** @brief 覆盖图标颜色，不改变标签颜色。 */
    ButtonBuilder& iconColor(const core::Color& value) { style_.icon = value; return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    ButtonBuilder& style(const ButtonStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    ButtonBuilder& theme(const theme::ThemeColorTokens& tokens, bool primary = true) {
        style_ = ButtonStyle(tokens, primary);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 设置圆角的逻辑半径。 */
    ButtonBuilder& radius(float value) { style_.radius = value; return *this; }
    /** @brief 设置不透明度；0 为透明，1 为完全不透明。 */
    ButtonBuilder& opacity(float value) { style_.opacity = std::clamp(value, 0.0f, 1.0f); return *this; }
    /** @brief 设置禁用状态，阻止该控件的正常用户操作。 */
    ButtonBuilder& disabled(bool value = true) { disabled_ = value; return *this; }
    /** @brief 按下该交互节点时保留已有键盘焦点。 */
    ButtonBuilder& preserveFocusOnPress(bool value = true) { preserveFocusOnPress_ = value; return *this; }
    /** @brief 设置视觉平移，不改变父布局分配的空间。 */
    ButtonBuilder& translate(float x, float y) { translateX_ = x; translateY_ = y; return *this; }
    /** @brief 设置横向视觉平移，不重新排列兄弟节点。 */
    ButtonBuilder& translateX(float value) { translateX_ = value; return *this; }
    /** @brief 设置纵向视觉平移，不重新排列兄弟节点。 */
    ButtonBuilder& translateY(float value) { translateY_ = value; return *this; }
    /** @brief 设置按压时的视觉缩放系数，1 不缩放。 */
    ButtonBuilder& pressScale(float value) { style_.pressScale = std::clamp(value, 0.80f, 1.0f); return *this; }
    /** @brief 设置边框宽度与颜色；宽度使用逻辑单位。 */
    ButtonBuilder& border(float width, const core::Color& color) { style_.border = {width, color}; return *this; }
    /** @brief 设置外阴影；模糊、偏移与扩张均使用逻辑单位。 */
    ButtonBuilder& shadow(float blur, float offsetX, float offsetY, const core::Color& color) {
        style_.shadow = {true, {offsetX, offsetY}, blur, 0.0f, color};
        return *this;
    }
    /** @brief 设置数据项配色或控件状态色。 */
    ButtonBuilder& colors(const core::Color& normal, const core::Color& hover, const core::Color& pressed) {
        style_.normal = normal;
        style_.hover = hover;
        style_.pressed = pressed;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    ButtonBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    ButtonBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定点击回调；回调被保存，在 Runtime 派发时调用。 */
    ButtonBuilder& onClick(std::function<void()> callback) { onClick_ = std::move(callback); return *this; }
    /** @brief 绑定被接受的指针按下回调。 */
    ButtonBuilder& onPress(std::function<void()> callback) { onPress_ = std::move(callback); return *this; }
    /** @brief 绑定捕获指针释放回调。 */
    ButtonBuilder& onRelease(std::function<void()> callback) { onRelease_ = std::move(callback); return *this; }
    /** @brief 注册每帧更新回调；参数为本帧秒数，启用时会持续请求更新。 */
    ButtonBuilder& onFrame(std::function<void(float)> callback) { onFrame_ = std::move(callback); return *this; }
    /** @brief 绑定上下文菜单请求；事件中包含指针位置与按钮。 */
    ButtonBuilder& onContextMenu(std::function<void(const core::PointerEvent&, const core::Rect&)> callback) {
        onContextMenu_ = std::move(callback);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float w = width_ * scale_;
        const float h = height_ * scale_;
        const float font = fontSize_ > 0.0f ? fontSize_ * scale_ : h * 0.46f;
        const float iconFont = iconSize_ > 0.0f ? iconSize_ * scale_ : font * 0.92f;
        const bool hasIcon = !icon_.empty();
        const bool hasText = !text_.empty();
        const float iconWidth = hasIcon ? iconFont * 1.15f : 0.0f;
        const float gap = hasIcon && hasText ? std::max(metrics_.spacing.small * scale_, h * 0.12f) : 0.0f;
        const float labelWidth = hasIcon && hasText
            ? std::max(0.0f, w - iconWidth - gap - metrics_.spacing.section * 2.0f * scale_)
            : w;
        core::Border border = style_.border;
        border.width *= scale_;

        core::Shadow shadow = style_.shadow;
        shadow.offset.x *= scale_;
        shadow.offset.y *= scale_;
        shadow.blur *= scale_;
        shadow.spread *= scale_;
        core::Color textColor = style_.text;
        core::Color iconColor = style_.icon;
        textColor.a *= style_.opacity;
        iconColor.a *= style_.opacity;
        const std::function<void()> onPress = onPress_;
        const std::function<void()> onRelease = onRelease_;

        auto root = layoutRoot(ui_.stack(id_))
            .size(w, h)
            .visualStateFrom(id_ + ".bg", style_.pressScale);
        if (hasX_) {
            root.x(x_);
        }
        if (hasY_) {
            root.y(y_);
        }
        root.content([&] {
                auto bg = ui_.rect(id_ + ".bg")
                    .size(w, h)
                    .states(style_.normal, style_.hover, style_.pressed)
                    .radius(style_.radius * scale_)
                    .opacity(style_.opacity)
                    .border(border)
                    .shadow(shadow)
                    .translate(translateX_, translateY_)
                    .transition(transition_)
                    .disabled(disabled_)
                    .preserveFocusOnPress(preserveFocusOnPress_)
                    .onClick(onClick_)
                    .accessible(core::AccessibleRole::Button, accessibleName_.empty() ? text_ : accessibleName_)
                    .onContextMenu(onContextMenu_);
                if (onPress) {
                    bg.onPress([onPress](const core::PointerEvent&, const core::Rect&) { onPress(); });
                }
                if (onRelease) {
                    bg.onRelease([onRelease](const core::PointerEvent&, const core::Rect&) { onRelease(); });
                }
                if (onFrame_) {
                    bg.onFrame(onFrame_);
                }
                bg.build();

                ui_.row(id_ + ".content")
                    .size(w, h)
                    .gap(gap)
                    .justifyContent(core::Align::CENTER)
                    .alignItems(core::Align::CENTER)
                    .content([&] {
                        if (hasIcon) {
                            ui_.text(id_ + ".icon")
                                .size(iconWidth, h)
                                .icon(icon_)
                                .fontSize(iconFont)
                                .lineHeight(iconFont)
                                .color(iconColor)
                                .horizontalAlign(core::HorizontalAlign::Center)
                                .verticalAlign(core::VerticalAlign::Center)
                                .transition(transition_)
                                .build();
                        }

                        if (hasText) {
                            ui_.text(id_ + ".text")
                                .size(labelWidth, h)
                                .text(text_)
                                .maxLines(1).overflow(core::overflow::Ellipsis)
                                .fontSize(font)
                                .lineHeight(font)
                                .color(textColor)
                                .horizontalAlign(hasIcon ? core::HorizontalAlign::Left : core::HorizontalAlign::Center)
                                .verticalAlign(core::VerticalAlign::Center)
                                .transition(transition_)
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
    std::string text_ = "Button";
    std::string accessibleName_;
    std::string icon_;
    ButtonStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_;
    std::function<void()> onClick_;
    std::function<void()> onPress_;
    std::function<void()> onRelease_;
    std::function<void(float)> onFrame_;
    std::function<void(const core::PointerEvent&, const core::Rect&)> onContextMenu_;
    float width_ = 200.0f;
    float height_ = 54.0f;
    float scale_ = 1.0f;
    float fontSize_ = 0.0f;
    float iconSize_ = 0.0f;
    float translateX_ = 0.0f;
    float translateY_ = 0.0f;
    float x_ = 0.0f;
    float y_ = 0.0f;
    bool disabled_ = false;
    bool preserveFocusOnPress_ = false;
    bool hasX_ = false;
    bool hasY_ = false;
};

/** @brief 创建按钮构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline ButtonBuilder button(core::dsl::Ui& ui, const std::string& id) {
    return ButtonBuilder(ui, id);
}

} // namespace components
