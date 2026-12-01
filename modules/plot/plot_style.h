#pragma once

#include <array>
#include <cmath>
#include <stdexcept>

namespace modules::plot {

/** @brief 绘图区的背景、坐标与交互配色；独立于数据序列颜色，可用于深浅主题。 */
struct PlotStyle {
    /** @brief 不透明绘图背景，RGBA 分量为 0..1；alpha 必须为 1。 */
    std::array<float, 4> background{.04f, .05f, .07f, 1};
    /** @brief 标题、刻度、轴名称、图例和标注文字色。 */
    std::array<float, 4> text{.85f, .88f, .94f, 1};
    /** @brief 绘图区网格线颜色。 */
    std::array<float, 4> grid{.16f, .18f, .22f, 1};
    /** @brief 坐标边框与三维轴线颜色。 */
    std::array<float, 4> axes{.5f, .55f, .65f, 1};
    /** @brief 数据光标与测距线颜色。 */
    std::array<float, 4> cursor{.9f, .9f, .9f, .6f};
    /** @brief 框选缩放区域颜色。 */
    std::array<float, 4> selection{.3f, .6f, 1, .2f};

    /** @brief 返回深色绘图区配色。 */
    static PlotStyle dark() { return {}; }

    /** @brief 返回浅色绘图区配色；数据序列仍由 Series::style 控制。 */
    static PlotStyle light() {
        PlotStyle style;
        style.background = {.985f, .988f, 1, 1};
        style.text = {.13f, .18f, .27f, 1};
        style.grid = {.82f, .85f, .9f, 1};
        style.axes = {.36f, .42f, .52f, 1};
        style.cursor = {.17f, .24f, .36f, .7f};
        style.selection = {.18f, .42f, .86f, .18f};
        return style;
    }

    /** @brief 检查颜色和背景不透明约束；非法值抛出 std::invalid_argument。 */
    void validate() const {
        for (const auto* color : {&background, &text, &grid, &axes, &cursor, &selection}) {
            for (float value : *color) {
                if (!std::isfinite(value) || value < 0 || value > 1) {
                    throw std::invalid_argument("plot: invalid style color");
                }
            }
        }
        if (background[3] != 1) {
            throw std::invalid_argument("plot: background must be opaque");
        }
    }

    /** @brief 比较全部视觉参数，用于避免重复失效离屏纹理。 */
    bool operator==(const PlotStyle& other) const {
        return background == other.background && text == other.text && grid == other.grid &&
               axes == other.axes && cursor == other.cursor && selection == other.selection;
    }
};

} // namespace modules::plot
