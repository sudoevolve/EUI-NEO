#pragma once

#include "core/render/render_types.h"

#include <algorithm>

namespace components::theme {

/** @brief 主题逻辑字号与行间距 token；不同语义层级可独立覆盖。 */
struct TypographyTokens {
    /** @brief micro 语义层级的逻辑字号。 */
    float micro = 11.0f;
    /** @brief caption 语义层级的逻辑字号。 */
    float caption = 12.0f;
    /** @brief hint 语义层级的逻辑字号。 */
    float hint = 13.0f;
    /** @brief label 语义层级的逻辑字号。 */
    float label = 14.0f;
    /** @brief option 语义层级的逻辑字号。 */
    float option = 15.0f;
    /** @brief body 语义层级的逻辑字号。 */
    float body = 16.0f;
    /** @brief input 语义层级的逻辑字号。 */
    float input = 17.0f;
    /** @brief control 语义层级的逻辑字号。 */
    float control = 18.0f;
    /** @brief cardTitle 语义层级的逻辑字号。 */
    float cardTitle = 19.0f;
    /** @brief subtitle 语义层级的逻辑字号。 */
    float subtitle = 20.0f;
    /** @brief title 语义层级的逻辑字号。 */
    float title = 22.0f;
    /** @brief heading 语义层级的逻辑字号。 */
    float heading = 24.0f;
    /** @brief headline 语义层级的逻辑字号。 */
    float headline = 27.0f;
    /** @brief displayCompact 语义层级的逻辑字号。 */
    float displayCompact = 30.0f;
    /** @brief display 语义层级的逻辑字号。 */
    float display = 31.0f;
    /** @brief hero 语义层级的逻辑字号。 */
    float hero = 42.0f;
    /** @brief lineGapTight 逻辑行间距。 */
    float lineGapTight = 3.0f;
    /** @brief lineGap 逻辑行间距。 */
    float lineGap = 4.0f;
    /** @brief lineGapRelaxed 逻辑行间距。 */
    float lineGapRelaxed = 5.0f;
    /** @brief lineGapLoose 逻辑行间距。 */
    float lineGapLoose = 6.0f;
    /** @brief lineGapComfortable 逻辑行间距。 */
    float lineGapComfortable = 7.0f;
    /** @brief lineGapWide 逻辑行间距。 */
    float lineGapWide = 8.0f;
};

/** @brief 主题布局间距 token，均为逻辑单位。 */
struct SpacingTokens {
    /** @brief hairline 语义层级的逻辑间距。 */
    float hairline = 1.0f;
    /** @brief micro 语义层级的逻辑间距。 */
    float micro = 2.0f;
    /** @brief tiny 语义层级的逻辑间距。 */
    float tiny = 4.0f;
    /** @brief small 语义层级的逻辑间距。 */
    float small = 6.0f;
    /** @brief compact 语义层级的逻辑间距。 */
    float compact = 8.0f;
    /** @brief control 语义层级的逻辑间距。 */
    float control = 10.0f;
    /** @brief content 语义层级的逻辑间距。 */
    float content = 12.0f;
    /** @brief section 语义层级的逻辑间距。 */
    float section = 16.0f;
    /** @brief large 语义层级的逻辑间距。 */
    float large = 20.0f;
    /** @brief panel 语义层级的逻辑间距。 */
    float panel = 24.0f;
    /** @brief header 语义层级的逻辑间距。 */
    float header = 30.0f;
    /** @brief page 语义层级的逻辑间距。 */
    float page = 40.0f;
    /** @brief overlay 语义层级的逻辑间距。 */
    float overlay = 48.0f;
};

/** @brief 主题圆角半径 token，均为逻辑单位。 */
struct RadiusTokens {
    /** @brief micro 语义层级的逻辑圆角半径。 */
    float micro = 2.0f;
    /** @brief tiny 语义层级的逻辑圆角半径。 */
    float tiny = 4.0f;
    /** @brief small 语义层级的逻辑圆角半径。 */
    float small = 6.0f;
    /** @brief control 语义层级的逻辑圆角半径。 */
    float control = 8.0f;
    /** @brief tooltip 语义层级的逻辑圆角半径。 */
    float tooltip = 9.0f;
    /** @brief popup 语义层级的逻辑圆角半径。 */
    float popup = 10.0f;
    /** @brief card 语义层级的逻辑圆角半径。 */
    float card = 12.0f;
    /** @brief elevated 语义层级的逻辑圆角半径。 */
    float elevated = 14.0f;
    /** @brief overlay 语义层级的逻辑圆角半径。 */
    float overlay = 16.0f;
    /** @brief section 语义层级的逻辑圆角半径。 */
    float section = 18.0f;
    /** @brief feature 语义层级的逻辑圆角半径。 */
    float feature = 22.0f;
    /** @brief full 语义层级的逻辑圆角半径。 */
    float full = 999.0f;
};

/** @brief 主题控件默认尺寸 token，均为逻辑单位。 */
struct ControlSizeTokens {
    /** @brief progress 控件的默认逻辑尺寸。 */
    float progress = 14.0f;
    /** @brief indicator 控件的默认逻辑尺寸。 */
    float indicator = 22.0f;
    /** @brief switchHeight 控件的默认逻辑尺寸。 */
    float switchHeight = 24.0f;
    /** @brief compact 控件的默认逻辑尺寸。 */
    float compact = 28.0f;
    /** @brief menuItem 控件的默认逻辑尺寸。 */
    float menuItem = 34.0f;
    /** @brief field 控件的默认逻辑尺寸。 */
    float field = 35.0f;
    /** @brief segmented 控件的默认逻辑尺寸。 */
    float segmented = 36.0f;
    /** @brief input 控件的默认逻辑尺寸。 */
    float input = 40.0f;
    /** @brief control 控件的默认逻辑尺寸。 */
    float control = 44.0f;
    /** @brief large 控件的默认逻辑尺寸。 */
    float large = 44.0f;
    /** @brief switchWidth 控件的默认逻辑尺寸。 */
    float switchWidth = 46.0f;
    /** @brief navigation 控件的默认逻辑尺寸。 */
    float navigation = 50.0f;
    /** @brief scrollbar 控件的默认逻辑尺寸。 */
    float scrollbar = 8.0f;
};

/** @brief 主题的字体、间距、圆角与控件尺寸集合。 */
struct ThemeMetricTokens {
    /** @brief 主题字号与行间距集合。 */
    TypographyTokens typography;
    /** @brief 布局间距 token 集合。 */
    SpacingTokens spacing;
    /** @brief 圆角半径 token 集合。 */
    RadiusTokens radius;
    /** @brief 各类控件的默认尺寸 token。 */
    ControlSizeTokens control;
};

/** @brief 主题基础色、明暗标记与逻辑尺寸集合。 */
struct ThemeColorTokens {
    /** @brief 背景填充色。 */
    core::Color background;
    /** @brief 主操作或主题强调色。 */
    core::Color primary;
    /** @brief 主内容表面色。 */
    core::Color surface;
    /** @brief 表面悬停色。 */
    core::Color surfaceHover;
    /** @brief 表面激活色。 */
    core::Color surfaceActive;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 是否为深色主题。 */
    bool dark = false;
    /** @brief 主题尺寸参数集合。 */
    ThemeMetricTokens metrics;
};

/** @brief 页面标题、正文、卡片等语义视觉参数。 */
struct PageVisualTokens {
    /** @brief 标题文本颜色。 */
    core::Color titleColor;
    /** @brief 副标题文本颜色。 */
    core::Color subtitleColor;
    /** @brief 页面正文颜色。 */
    core::Color bodyColor;
    /** @brief 普通卡片填充色。 */
    core::Color cardColor;
    /** @brief 次要卡片填充色。 */
    core::Color mutedCardColor;
    /** @brief 弱强调填充色。 */
    core::Color softAccentColor;
    /** @brief 头部顶部逻辑内缩。 */
    float headerTopInset = 24.0f;
    /** @brief 标题与副标题逻辑间距。 */
    float headerTitleGap = 30.0f;
    /** @brief 头部与正文逻辑间距。 */
    float headerContentGap = 40.0f;
    /** @brief 头部标题逻辑字号。 */
    float headerTitleSize = 31.0f;
    /** @brief 头部副标题逻辑字号。 */
    float headerSubtitleSize = 20.0f;
    /** @brief 页面区块逻辑间距。 */
    float sectionGap = 16.0f;
    /** @brief 页面区块逻辑内缩。 */
    float sectionInset = 20.0f;
    /** @brief 页面区块逻辑圆角半径。 */
    float sectionRounding = 18.0f;
    /** @brief 正文标签逻辑字号。 */
    float labelSize = 17.0f;
    /** @brief 字段默认逻辑高度。 */
    float fieldHeight = 35.0f;
};

/** @brief 输入字段、选项弹层的填充、阴影与圆角参数。 */
struct FieldVisualTokens {
    /** @brief 字段逻辑圆角半径。 */
    float rounding = 6.0f;
    /** @brief 字段内容横向逻辑内缩。 */
    float horizontalInset = 10.0f;
    /** @brief 聚焦指示边框逻辑宽度。 */
    float focusLineHeight = 2.0f;
    /** @brief 字段边框逻辑宽度。 */
    float borderLineHeight = 1.0f;
    /** @brief 弹层逻辑圆角半径。 */
    float popupRounding = 10.0f;
    /** @brief 弹层与字段的逻辑重叠距离。 */
    float popupOverlap = 1.0f;
    /** @brief 弹层阴影 RGBA 色。 */
    core::Color popupShadowColor;
    /** @brief 弹层阴影逻辑模糊半径。 */
    float popupShadowBlur = 0.0f;
    /** @brief 弹层阴影逻辑纵向偏移。 */
    float popupShadowOffsetY = 0.0f;
};

/** @brief 页面头部元素的位置与可用尺寸。 */
struct PageHeaderLayout {
    /** @brief 标题起始逻辑纵坐标。 */
    float titleY = 0.0f;
    /** @brief 副标题起始逻辑纵坐标。 */
    float subtitleY = 0.0f;
    /** @brief 正文起始逻辑纵坐标。 */
    float contentY = 0.0f;
};

/** @brief 按浮点 RGB 和可选 alpha 构造主题颜色。 */
inline core::Color color(float r, float g, float b, float a = 1.0f) {
    return {r, g, b, a};
}

/** @brief 取得内置主题默认强调色。 */
inline core::Color defaultPrimary(float a = 1.0f) {
    return color(56.0f / 255.0f, 113.0f / 255.0f, 224.0f / 255.0f, a);
}

/** @brief 返回替换 alpha 分量的颜色，不修改原颜色。 */
inline core::Color withAlpha(core::Color value, float alpha) {
    value.a = std::clamp(alpha, 0.0f, 1.0f);
    return value;
}

/** @brief 返回按给定系数缩放 alpha 的颜色。 */
inline core::Color withOpacity(core::Color value, float opacity) {
    value.a *= std::clamp(opacity, 0.0f, 1.0f);
    return value;
}

/** @brief 生成浅色主题参数。 */
inline ThemeColorTokens light() {
    return {
        color(0.95f, 0.95f, 0.97f),
        defaultPrimary(),
        color(1.00f, 1.00f, 1.00f),
        color(0.90f, 0.90f, 0.90f),
        color(0.80f, 0.80f, 0.80f),
        color(0.00f, 0.00f, 0.00f),
        color(0.80f, 0.80f, 0.80f),
        false
    };
}

/** @brief 生成深色主题参数。 */
inline ThemeColorTokens dark() {
    return {
        color(0.10f, 0.10f, 0.12f),
        defaultPrimary(),
        color(0.15f, 0.15f, 0.18f),
        color(0.25f, 0.25f, 0.28f),
        color(0.35f, 0.35f, 0.38f),
        color(1.00f, 1.00f, 1.00f),
        color(0.30f, 0.30f, 0.30f),
        true
    };
}

/** @brief 由基础主题推导页面标题、正文与卡片的语义视觉参数。 */
inline PageVisualTokens pageVisuals(const ThemeColorTokens& tokens) {
    const ThemeMetricTokens& metrics = tokens.metrics;
    return {
        withAlpha(tokens.text, 0.98f),
        withAlpha(tokens.text, 0.72f),
        withAlpha(tokens.text, 0.68f),
        tokens.surface,
        tokens.surfaceHover,
        withAlpha(tokens.primary, 0.16f),
        metrics.spacing.panel,
        metrics.spacing.header,
        metrics.spacing.page,
        metrics.typography.display,
        metrics.typography.subtitle,
        metrics.spacing.section,
        metrics.spacing.large,
        metrics.radius.section,
        metrics.typography.input,
        metrics.control.field
    };
}

/** @brief 由基础主题推导输入字段和弹层视觉参数。 */
inline FieldVisualTokens fieldVisuals(const ThemeColorTokens& tokens) {
    FieldVisualTokens result;
    result.rounding = tokens.metrics.radius.small;
    result.horizontalInset = tokens.metrics.spacing.control;
    result.focusLineHeight = tokens.metrics.spacing.micro;
    result.borderLineHeight = tokens.metrics.spacing.hairline;
    result.popupRounding = tokens.metrics.radius.popup;
    result.popupOverlap = tokens.metrics.spacing.hairline;
    result.popupShadowColor = tokens.dark
        ? color(0.0f, 0.0f, 0.0f, 0.28f)
        : color(0.10f, 0.14f, 0.22f, 0.14f);
    result.popupShadowBlur = tokens.dark ? 18.0f : 12.0f;
    result.popupShadowOffsetY = tokens.dark ? 8.0f : 5.0f;
    return result;
}

/** @brief 由主题和基础填充色计算字段背景。 */
inline core::Color resolveFieldFill(const ThemeColorTokens& tokens,
                                    core::Color baseColor,
                                    float hoverAmount,
                                    float activeAmount) {
    const float hover = std::clamp(hoverAmount, 0.0f, 1.0f);
    const float active = std::clamp(activeAmount, 0.0f, 1.0f);
    const core::Color base = baseColor.a > 0.0f ? baseColor : tokens.surface;
    const core::Color hoverColor = baseColor.a > 0.0f
        ? core::mixColor(base, tokens.surfaceHover, 0.65f)
        : tokens.surfaceHover;
    return core::mixColor(core::mixColor(base, tokens.surfaceActive, active), hoverColor, hover);
}

/** @brief 由基础色推导按钮悬停色。 */
inline core::Color buttonHover(const ThemeColorTokens& tokens, core::Color base) {
    return core::mixColor(base, tokens.dark ? color(1.0f, 1.0f, 1.0f, base.a) : tokens.primary, tokens.dark ? 0.16f : 0.10f);
}

/** @brief 由基础色推导按钮按下色。 */
inline core::Color buttonPressed(const ThemeColorTokens& tokens, core::Color base) {
    return core::mixColor(base, tokens.dark ? color(0.0f, 0.0f, 0.0f, base.a) : tokens.surfaceActive, tokens.dark ? 0.34f : 0.22f);
}

/** @brief 设置边框宽度与颜色；宽度使用逻辑单位。 */
inline core::Border border(const ThemeColorTokens& tokens, float width = 1.0f, float opacity = 1.0f) {
    return {width, withOpacity(tokens.border, opacity)};
}

/** @brief 按主题构造按钮边框。 */
inline core::Border buttonBorder(const ThemeColorTokens& tokens, bool primary = true) {
    return {1.0f, primary ? withAlpha(tokens.primary, 0.58f) : withOpacity(tokens.border, 0.70f)};
}

/** @brief 设置外阴影；模糊、偏移与扩张均使用逻辑单位。 */
inline core::Shadow shadow(const ThemeColorTokens& tokens,
                           float blur,
                           float offsetY,
                           float darkAlpha,
                           float lightAlpha) {
    return {
        true,
        {0.0f, offsetY},
        blur,
        0.0f,
        tokens.dark ? color(0.0f, 0.0f, 0.0f, darkAlpha) : color(0.10f, 0.14f, 0.22f, lightAlpha)
    };
}

/** @brief 按主题构造按钮阴影。 */
inline core::Shadow buttonShadow(const ThemeColorTokens& tokens) {
    return shadow(tokens, 14.0f, 4.0f, 0.22f, 0.10f);
}

/** @brief 按主题构造面板阴影。 */
inline core::Shadow panelShadow(const ThemeColorTokens& tokens) {
    return shadow(tokens, 24.0f, 8.0f, 0.28f, 0.12f);
}

/** @brief 按主题构造弹层阴影。 */
inline core::Shadow popupShadow(const ThemeColorTokens& tokens) {
    const FieldVisualTokens field = fieldVisuals(tokens);
    return {true, {0.0f, field.popupShadowOffsetY}, field.popupShadowBlur, 0.0f, field.popupShadowColor};
}

} // namespace components::theme
