#pragma once

#include "components/theme.h"
#include "core/dsl.h"

#include <string>

namespace components {

/** @brief 面板的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct PanelStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    PanelStyle() : PanelStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit PanelStyle(const theme::ThemeColorTokens& tokens) {
        color = tokens.surface;
        border = theme::border(tokens);
        shadow = theme::panelShadow(tokens);
        radius = theme::pageVisuals(tokens).sectionRounding;
    }

    /** @brief RGBA 绘制颜色。 */
    core::Color color;
    /** @brief 线性渐变填充配置。 */
    core::Gradient gradient;
    /** @brief 边框样式或颜色。 */
    core::Border border;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 圆角逻辑半径。 */
    float radius = 12.0f;
    /** @brief 不透明度，0 为透明、1 为不透明。 */
    float opacity = 1.0f;
};

/** @brief 创建面板构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline core::dsl::RectBuilder panel(core::dsl::Ui& ui, const std::string& id, const PanelStyle& style) {
    auto builder = ui.rect(id);
    builder.color(style.color)
        .gradient(style.gradient)
        .border(style.border)
        .shadow(style.shadow)
        .radius(style.radius)
        .opacity(style.opacity);
    return builder;
}

/** @brief 创建面板构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline core::dsl::RectBuilder panel(core::dsl::Ui& ui, const std::string& id) {
    return panel(ui, id, PanelStyle{});
}

/** @brief 创建面板构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline core::dsl::RectBuilder panel(core::dsl::Ui& ui, const std::string& id, const theme::ThemeColorTokens& tokens) {
    return panel(ui, id, PanelStyle(tokens));
}

} // namespace components
