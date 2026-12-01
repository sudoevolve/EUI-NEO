#pragma once

#include "components/theme.h"
#include "core/dsl.h"
#include "core/render/text.h"

#include <string>

namespace components {

/** @copydoc core::TextStyle */
using TextStyle = core::TextStyle;

/** @brief 由主题生成正文样式；可同时指定初始文本。 */
inline TextStyle bodyTextStyle(const theme::ThemeColorTokens& tokens, const std::string& value = "") {
    TextStyle style;
    style.text = value;
    style.color = theme::pageVisuals(tokens).bodyColor;
    style.fontSize = theme::pageVisuals(tokens).labelSize;
    return style;
}

/** @brief 由主题生成页面标题样式。 */
inline TextStyle titleTextStyle(const theme::ThemeColorTokens& tokens, const std::string& value = "") {
    TextStyle style;
    style.text = value;
    style.color = theme::pageVisuals(tokens).titleColor;
    style.fontSize = theme::pageVisuals(tokens).headerTitleSize;
    return style;
}

/** @brief 由主题生成副标题样式。 */
inline TextStyle subtitleTextStyle(const theme::ThemeColorTokens& tokens, const std::string& value = "") {
    TextStyle style;
    style.text = value;
    style.color = theme::pageVisuals(tokens).subtitleColor;
    style.fontSize = theme::pageVisuals(tokens).headerSubtitleSize;
    return style;
}

/** @brief 创建采用主题或传入样式的文本构建器。 */
inline core::dsl::TextBuilder text(core::dsl::Ui& ui, const std::string& id) {
    auto builder = ui.text(id);
    builder.color(theme::dark().text);
    return builder;
}

/** @brief 创建采用主题或传入样式的文本构建器。 */
inline core::dsl::TextBuilder text(core::dsl::Ui& ui, const std::string& id, const theme::ThemeColorTokens& tokens) {
    auto builder = ui.text(id);
    builder.color(tokens.text);
    return builder;
}

/** @brief 创建采用主题或传入样式的文本构建器。 */
inline core::dsl::TextBuilder text(core::dsl::Ui& ui, const std::string& id, const TextStyle& style) {
    auto builder = ui.text(id);
    builder.text(style.text)
        .fontFamily(style.fontFamily)
        .fontSize(style.fontSize)
        .fontWeight(style.fontWeight)
        .color(style.color)
        .maxWidth(style.maxWidth)
        .wrap(style.wrap)
        .overflow(style.overflow)
        .maxLines(style.maxLines)
        .horizontalAlign(style.horizontalAlign)
        .verticalAlign(style.verticalAlign)
        .lineHeight(style.lineHeight);
    return builder;
}

} // namespace components
