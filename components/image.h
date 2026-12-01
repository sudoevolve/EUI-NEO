#pragma once

#include "components/theme.h"
#include "core/dsl.h"

#include <string>

namespace components {

/** @brief 主题图片的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct ImageStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    ImageStyle() : ImageStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit ImageStyle(const theme::ThemeColorTokens& tokens) {
        tint = theme::color(1.0f, 1.0f, 1.0f, 1.0f);
        radius = theme::pageVisuals(tokens).sectionRounding;
    }

    /** @brief 与图像像素相乘的 RGBA 调色值。 */
    core::Color tint;
    /** @brief 圆角逻辑半径。 */
    float radius = 0.0f;
    /** @brief 不透明度，0 为透明、1 为不透明。 */
    float opacity = 1.0f;
};

/** @brief 创建采用主题或传入样式的图片构建器。 */
inline core::dsl::ImageBuilder image(core::dsl::Ui& ui, const std::string& id, const ImageStyle& style) {
    auto builder = ui.image(id);
    builder.tint(style.tint)
        .radius(style.radius)
        .opacity(style.opacity);
    return builder;
}

/** @brief 创建采用主题或传入样式的图片构建器。 */
inline core::dsl::ImageBuilder image(core::dsl::Ui& ui, const std::string& id) {
    return image(ui, id, ImageStyle{});
}

/** @brief 创建采用主题或传入样式的图片构建器。 */
inline core::dsl::ImageBuilder image(core::dsl::Ui& ui, const std::string& id, const theme::ThemeColorTokens& tokens) {
    return image(ui, id, ImageStyle(tokens));
}

} // namespace components
