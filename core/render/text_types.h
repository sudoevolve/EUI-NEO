#pragma once

#include "core/render/render_types.h"

#include <string>

namespace core {

enum class HorizontalAlign {
    Left,
    Center,
    Right
};

enum class VerticalAlign {
    Top,
    Center,
    Bottom
};

/** @brief 文本超出排版宽度时的显示方式；Ellipsis 在末尾添加省略号。 */
enum class overflow {
    Visible,
    Clip,
    Ellipsis
};

struct TextStyle {
    std::string text;
    std::string fontFamily;
    float fontSize = 16.0f;
    int fontWeight = 400;
    Color color = {1.0f, 1.0f, 1.0f, 1.0f};
    float maxWidth = 0.0f;
    bool wrap = false;
    HorizontalAlign horizontalAlign = HorizontalAlign::Left;
    VerticalAlign verticalAlign = VerticalAlign::Top;
    float lineHeight = 0.0f;
    core::overflow overflow = core::overflow::Visible;
    int maxLines = 0; // 0 表示不限制行数。
};

} // namespace core
