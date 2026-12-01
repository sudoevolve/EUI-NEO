#pragma once

#include "core/render/render_types.h"

#include <string>

namespace core {

/** @brief 文本绘制锚点的水平对齐。 */
enum class HorizontalAlign {
    Left /**< 靠左对齐。 */,
    Center /**< 居中对齐。 */,
    Right /**< 靠右对齐。 */
};

/** @brief 文本绘制锚点的垂直对齐。 */
enum class VerticalAlign {
    Top /**< 顶部对齐。 */,
    Center /**< 居中对齐。 */,
    Bottom /**< 底部对齐。 */
};

/** @brief 文本超出排版宽度时的显示方式；Ellipsis 在末尾添加省略号。 */
enum class overflow {
    Visible /**< 允许文字超出布局框显示。 */,
    Clip /**< 硬裁剪，边缘可能切到半个字。 */,
    Ellipsis /**< 预留尾部省略号并隐藏多余文字。 */
};

/** @brief 文本排版与颜色配置；保留完整原文，overflow 与 maxLines 仅影响显示。 */
struct TextStyle {
    /** @brief UTF-8 显示文本。 */
    std::string text;
    /** @brief 字体族或字体文件；不可用时按字体栈回退。 */
    std::string fontFamily;
    /** @brief 逻辑字号，由渲染阶段应用 DPI 与 UI 缩放。 */
    float fontSize = 16.0f;
    /** @brief 字体粗细请求，通常 400 正常、700 粗体。 */
    int fontWeight = 400;
    /** @brief RGBA 绘制颜色。 */
    Color color = {1.0f, 1.0f, 1.0f, 1.0f};
    /** @brief 文本排版逻辑宽度；0 不显式限制。 */
    float maxWidth = 0.0f;
    /** @brief 是否按可用排版宽度换行。 */
    bool wrap = false;
    /** @brief 文本水平对齐方式。 */
    HorizontalAlign horizontalAlign = HorizontalAlign::Left;
    /** @brief 文本垂直对齐方式。 */
    VerticalAlign verticalAlign = VerticalAlign::Top;
    /** @brief 逻辑行高；0 使用字号推导的默认值。 */
    float lineHeight = 0.0f;
    /** @brief 超出文本区域时的显示、裁剪或省略策略。 */
    core::overflow overflow = core::overflow::Visible;
    /** @brief 最大显示行数；0 不限行，不自动开启 wrap。 */
    int maxLines = 0; // 0 表示不限制行数。
};

} // namespace core
