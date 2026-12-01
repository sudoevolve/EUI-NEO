#pragma once

#include "components/theme.h"
#include "core/dsl.h"

#include <algorithm>
#include <string>

namespace components {

/** @brief 布局调试叠层的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct LayoutDebugStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    LayoutDebugStyle() = default;

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit LayoutDebugStyle(const theme::ThemeColorTokens& tokens) {
        stroke = tokens.metrics.spacing.hairline;
        labelFontSize = tokens.metrics.typography.caption;
        labelLineHeight = tokens.metrics.typography.caption + tokens.metrics.typography.lineGap;
        labelX = tokens.metrics.spacing.compact;
        labelY = tokens.metrics.spacing.small;
        labelHeight = tokens.metrics.typography.control;
    }

    /** @brief 调试边界颜色，RGBA 分量使用 0..1。 */
    core::Color frame = theme::color(0.96f, 0.32f, 0.38f, 0.64f);
    /** @brief 左上右下的逻辑内边距。 */
    core::Color padding = theme::color(0.95f, 0.70f, 0.20f, 0.34f);
    /** @brief 调试内容区域颜色，RGBA 分量使用 0..1。 */
    core::Color content = theme::color(0.28f, 0.58f, 0.98f, 0.56f);
    /** @brief 标签颜色，RGBA 分量使用 0..1。 */
    core::Color label = theme::color(0.92f, 0.95f, 1.0f, 0.88f);
    /** @brief 调试边框逻辑线宽。 */
    float stroke = 1.0f;
    /** @brief 调试标签逻辑字号。 */
    float labelFontSize = 12.0f;
    /** @brief 调试标签逻辑行高。 */
    float labelLineHeight = 16.0f;
    /** @brief 调试标签横向逻辑偏移。 */
    float labelX = 8.0f;
    /** @brief 调试标签纵向逻辑偏移。 */
    float labelY = 6.0f;
    /** @brief 调试标签逻辑高度。 */
    float labelHeight = 18.0f;
};

/** @brief 在指定逻辑区域绘制布局边界、内边距和标签，不代替正常布局。 */
inline void layoutDebugOverlay(core::dsl::Ui& ui,
                               const std::string& id,
                               float width,
                               float height,
                               float inset,
                               const std::string& label = "",
                               const LayoutDebugStyle& style = LayoutDebugStyle{}) {
    const float safeWidth = std::max(0.0f, width);
    const float safeHeight = std::max(0.0f, height);
    const float safeInset = std::min(std::max(0.0f, inset), std::min(safeWidth, safeHeight) * 0.5f);
    const float contentWidth = std::max(0.0f, safeWidth - safeInset * 2.0f);
    const float contentHeight = std::max(0.0f, safeHeight - safeInset * 2.0f);
    const float stroke = std::max(1.0f, style.stroke);

    ui.stack(id)
        .size(safeWidth, safeHeight)
        .content([&] {
            ui.rect(id + ".frame.top").size(safeWidth, stroke).color(style.frame).build();
            ui.rect(id + ".frame.left").size(stroke, safeHeight).color(style.frame).build();
            ui.rect(id + ".frame.right").position(std::max(0.0f, safeWidth - stroke), 0.0f).size(stroke, safeHeight).color(style.frame).build();
            ui.rect(id + ".frame.bottom").position(0.0f, std::max(0.0f, safeHeight - stroke)).size(safeWidth, stroke).color(style.frame).build();

            if (safeInset > 0.0f) {
                ui.rect(id + ".padding.top").size(safeWidth, safeInset).color(theme::withOpacity(style.padding, 0.07f)).build();
                ui.rect(id + ".padding.left").size(safeInset, safeHeight).color(theme::withOpacity(style.padding, 0.07f)).build();
                ui.rect(id + ".padding.right").position(safeWidth - safeInset, 0.0f).size(safeInset, safeHeight).color(theme::withOpacity(style.padding, 0.07f)).build();
                ui.rect(id + ".padding.bottom").position(0.0f, safeHeight - safeInset).size(safeWidth, safeInset).color(theme::withOpacity(style.padding, 0.07f)).build();

                ui.rect(id + ".content.top").position(safeInset, safeInset).size(contentWidth, stroke).color(style.content).build();
                ui.rect(id + ".content.left").position(safeInset, safeInset).size(stroke, contentHeight).color(style.content).build();
                ui.rect(id + ".content.right").position(safeInset + contentWidth - stroke, safeInset).size(stroke, contentHeight).color(style.content).build();
                ui.rect(id + ".content.bottom").position(safeInset, safeInset + contentHeight - stroke).size(contentWidth, stroke).color(style.content).build();
            }

            if (!label.empty()) {
                ui.text(id + ".label")
                    .position(style.labelX, style.labelY)
                    .size(std::max(0.0f, safeWidth - style.labelX * 2.0f), style.labelHeight)
                    .text(label)
                    .fontSize(style.labelFontSize)
                    .lineHeight(style.labelLineHeight)
                    .color(style.label)
                    .build();
            }
        })
        .build();
}

} // namespace components
