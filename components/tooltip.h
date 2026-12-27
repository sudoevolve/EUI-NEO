#pragma once

#include "components/theme.h"
#include "core/dsl.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace components {

/** @brief 悬停提示的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct TooltipStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    TooltipStyle() : TooltipStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit TooltipStyle(const theme::ThemeColorTokens& tokens) {
        background = tokens.dark
            ? core::mixColor(tokens.surface, theme::color(0.0f, 0.0f, 0.0f), 0.18f)
            : theme::color(1.0f, 1.0f, 1.0f, 0.96f);
        text = tokens.text;
        border = theme::withOpacity(tokens.border, 0.76f);
        radius = tokens.metrics.radius.tooltip;
    }

    /** @brief 背景填充色。 */
    core::Color background;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 外阴影参数。 */
    core::Shadow shadow = {true, {0.0f, 4.0f}, 12.0f, 0.0f, theme::color(0.0f, 0.0f, 0.0f, 0.16f)};
    /** @brief 圆角逻辑半径。 */
    float radius = 9.0f;
};

/** @brief 悬停提示声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class TooltipBuilder {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    TooltipBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~TooltipBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定图片或 SVG 来源；支持情况由图元类型决定。 */
    TooltipBuilder& source(const std::string& value) { sourceId_ = value; return *this; }
    /** @brief 设置提示框显示的 UTF-8 文本。 */
    TooltipBuilder& value(const std::string& value) { text_ = value; return *this; }
    /** @brief 指定提示框所指向的逻辑位置。 */
    TooltipBuilder& anchor(float x, float y) { anchorX_ = x; anchorY_ = y; return *this; }
    /** @brief 设置提示框定位允许使用的窗口逻辑宽高。 */
    TooltipBuilder& bounds(float width, float height) { boundsWidth_ = width; boundsHeight_ = height; return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    TooltipBuilder& style(const TooltipStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    TooltipBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = TooltipStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    TooltipBuilder& zIndex(int value) { zIndex_ = value; return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float tooltipWidth = std::min(maxWidth_, std::max(minWidth_, boundsWidth_ - metrics_.control.control));
        const float stackHeight = panelHeight_ + pointerHeight_;
        const float leftLimit = margin_;
        const float rightLimit = std::max(margin_, boundsWidth_ - tooltipWidth - margin_);
        const float tooltipX = std::clamp(anchorX_ - tooltipWidth * 0.5f, leftLimit, rightLimit);
        const bool belowAnchor = anchorY_ - stackHeight - gap_ < topLimit_;
        const float wantedY = belowAnchor ? anchorY_ + gap_ : anchorY_ - stackHeight - gap_;
        const float bottomLimit = std::max(topLimit_, boundsHeight_ - stackHeight - bottomMargin_);
        const float tooltipY = std::clamp(wantedY, topLimit_, bottomLimit);
        const float panelY = belowAnchor ? pointerHeight_ : 0.0f;
        const float pointerY = belowAnchor ? 0.0f : panelHeight_;
        const float pointerX = std::clamp(
            anchorX_ - tooltipX,
            pointerHalfWidth_ + metrics_.typography.lineGapRelaxed,
            tooltipWidth - pointerHalfWidth_ - metrics_.typography.lineGapRelaxed);

        ui_.stack(id_)
            .x(tooltipX)
            .y(tooltipY)
            .size(tooltipWidth, stackHeight)
            .zIndex(zIndex_)
            .hoverOpacityFrom(sourceId_)
            .content([&] {
                const std::vector<core::Vec2> pointerPoints = belowAnchor
                    ? std::vector<core::Vec2>{
                        {pointerX, 0.0f},
                        {pointerX + pointerHalfWidth_, pointerHeight_},
                        {pointerX - pointerHalfWidth_, pointerHeight_}
                    }
                    : std::vector<core::Vec2>{
                        {pointerX - pointerHalfWidth_, 0.0f},
                        {pointerX + pointerHalfWidth_, 0.0f},
                        {pointerX, pointerHeight_}
                    };

                ui_.polygon(id_ + ".pointer")
                    .y(pointerY)
                    .size(tooltipWidth, pointerHeight_)
                    .points(pointerPoints)
                    .color(style_.background)
                    .radius(pointerRadius_)
                    .build();

                ui_.rect(id_ + ".bg")
                    .y(panelY)
                    .size(tooltipWidth, panelHeight_)
                    .color(style_.background)
                    .radius(style_.radius)
                    .border(metrics_.spacing.hairline, style_.border)
                    .shadow(style_.shadow)
                    .build();

                ui_.text(id_ + ".text")
                    .x(textPaddingX_)
                    .y(panelY)
                    .size(std::max(0.0f, tooltipWidth - textPaddingX_ * 2.0f), panelHeight_)
                    .text(text_)
                    .fontSize(metrics_.typography.hint)
                    .lineHeight(metrics_.typography.hint + metrics_.typography.lineGapTight)
                    .color(style_.text)
                    .horizontalAlign(core::HorizontalAlign::Center)
                    .verticalAlign(core::VerticalAlign::Center)
                    .build();
            })
            .build();
    }

private:
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    std::string sourceId_;
    std::string text_;
    TooltipStyle style_;
    theme::ThemeMetricTokens metrics_;
    float anchorX_ = 0.0f;
    float anchorY_ = 0.0f;
    float boundsWidth_ = 206.0f;
    float boundsHeight_ = 236.0f;
    float minWidth_ = 86.0f;
    float maxWidth_ = 112.0f;
    float panelHeight_ = 32.0f;
    float pointerHeight_ = 8.0f;
    float pointerHalfWidth_ = 7.0f;
    float pointerRadius_ = 2.8f;
    float textPaddingX_ = 10.0f;
    float margin_ = 12.0f;
    float bottomMargin_ = 14.0f;
    float topLimit_ = 44.0f;
    float gap_ = 0.0f;
    int zIndex_ = 10;
};

/** @brief 创建悬停提示构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline TooltipBuilder tooltip(core::dsl::Ui& ui, const std::string& id) {
    return TooltipBuilder(ui, id);
}

} // namespace components
