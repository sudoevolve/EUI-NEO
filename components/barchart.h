#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "components/tooltip.h"
#include "core/dsl.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace components {

/** @brief 柱状图的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct BarChartStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    BarChartStyle() : BarChartStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit BarChartStyle(const theme::ThemeColorTokens& tokens) {
        background = tokens.surface;
        title = tokens.text;
        label = theme::withOpacity(tokens.text, 0.56f);
        grid = theme::withOpacity(tokens.border, tokens.dark ? 0.38f : 0.36f);
        tooltipBackground = tokens.dark
            ? core::mixColor(tokens.surface, theme::color(0.0f, 0.0f, 0.0f), 0.18f)
            : theme::color(1.0f, 1.0f, 1.0f, 0.96f);
        tooltipText = tokens.text;
        border = theme::withOpacity(tokens.border, 0.76f);
        shadow = theme::shadow(tokens, 18.0f, 4.0f, 0.20f, 0.10f);
        radius = tokens.metrics.radius.section;
        palette = {
            theme::color(0.22f, 0.50f, 0.88f),
            theme::color(0.20f, 0.76f, 0.58f),
            theme::color(0.98f, 0.62f, 0.15f),
            theme::color(0.86f, 0.28f, 0.44f)
        };
    }

    /** @brief 背景填充色。 */
    core::Color background;
    /** @brief 标题颜色，RGBA 分量使用 0..1。 */
    core::Color title;
    /** @brief 标签颜色，RGBA 分量使用 0..1。 */
    core::Color label;
    /** @brief 图表网格线颜色。 */
    core::Color grid;
    /** @brief 数据提示框背景色。 */
    core::Color tooltipBackground;
    /** @brief 数据提示框文字色。 */
    core::Color tooltipText;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 数据项按顺序使用的调色板。 */
    std::vector<core::Color> palette;
    /** @brief 圆角逻辑半径。 */
    float radius = 18.0f;
};

/** @brief 柱状图声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class BarChartBuilder : public ComponentLayout<BarChartBuilder> {
    struct TooltipItem {
        std::string sourceId;
        std::string text;
        float x = 0.0f;
        float y = 0.0f;
    };

public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    BarChartBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~BarChartBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    BarChartBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置窗口或组件标题文本。 */
    BarChartBuilder& title(const std::string& value) { title_ = value; return *this; }
    /** @brief 提供图表数据值；顺序与标签一致。 */
    BarChartBuilder& values(std::vector<float> value) { values_ = std::move(value); return *this; }
    /** @brief 设置与数据项对应的显示标签。 */
    BarChartBuilder& labels(std::vector<std::string> value) { labels_ = std::move(value); return *this; }
    /** @brief 设置数据项配色或控件状态色。 */
    BarChartBuilder& colors(std::vector<core::Color> value) { style_.palette = std::move(value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    BarChartBuilder& style(const BarChartStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    BarChartBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = BarChartStyle(tokens);
        tokens_ = tokens;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    BarChartBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        if (values_.empty()) {
            values_ = {0.92f, 0.36f, 0.68f, 0.52f};
        }
        if (labels_.empty()) {
            labels_ = {"D1", "D2", "D3", "D4"};
        }

        const theme::ThemeMetricTokens& metrics = tokens_.metrics;
        const float titleX = metrics.spacing.large;
        const float plotX = 32.0f;
        const float plotY = 70.0f;
        const float plotWidth = std::max(1.0f, width_ - 64.0f);
        const float plotHeight = std::max(1.0f, height_ - 112.0f);
        const float bottomY = plotY + plotHeight;
        const int count = static_cast<int>(values_.size());
        const float slotWidth = plotWidth / static_cast<float>(std::max(1, count));
        const float barWidth = std::min(32.0f, std::max(18.0f, slotWidth * 0.54f));

        layoutRoot(ui_.stack(id_))
            .size(width_, height_)
            .content([&] {
                ui_.rect(id_ + ".bg")
                    .size(width_, height_)
                    .color(style_.background)
                    .radius(style_.radius)
                    .border(1.0f, style_.border)
                    .shadow(style_.shadow)
                    .build();

                ui_.text(id_ + ".title")
                    .x(titleX)
                    .y(metrics.typography.control)
                    .size(std::max(0.0f, width_ - titleX * 2.0f), metrics.control.compact)
                    .text(title_)
                    .fontSize(metrics.typography.title)
                    .lineHeight(metrics.typography.title + metrics.typography.lineGap)
                    .color(style_.title)
                    .build();

                for (int line = 0; line < 4; ++line) {
                    const float y = plotY + static_cast<float>(line) * plotHeight / 3.0f;
                    ui_.rect(id_ + ".grid." + std::to_string(line))
                        .x(plotX)
                        .y(y)
                        .size(plotWidth, metrics.spacing.hairline)
                        .color(style_.grid)
                        .build();
                }

                std::vector<TooltipItem> tooltips;
                tooltips.reserve(values_.size());
                for (int index = 0; index < count; ++index) {
                    const float value = std::clamp(values_[index], 0.0f, 1.0f);
                    const float barHeight = std::max(8.0f, value * plotHeight);
                    const float x = plotX + static_cast<float>(index) * slotWidth + (slotWidth - barWidth) * 0.5f;
                    const float y = bottomY - barHeight;
                    const core::Color color = style_.palette.empty()
                        ? theme::color(0.22f, 0.50f, 0.88f)
                        : style_.palette[index % static_cast<int>(style_.palette.size())];
                    const std::string barId = id_ + ".bar." + std::to_string(index);

                    ui_.rect(barId)
                        .x(x)
                        .y(y)
                        .size(barWidth, barHeight)
                        .states(color,
                                core::mixColor(color, theme::color(1.0f, 1.0f, 1.0f), 0.18f),
                                core::mixColor(color, theme::color(0.0f, 0.0f, 0.0f), 0.12f))
                        .radius(std::min(metrics.radius.popup, barWidth * 0.34f))
                        .instantStates()
                        .transition(transition_)
                        .animate(core::AnimProperty::Frame | core::AnimProperty::Color)
                        .build();

                    tooltips.push_back({barId, dataLabel(index) + "  " + percent(value), x + barWidth * 0.5f, y});

                    ui_.text(id_ + ".label." + std::to_string(index))
                        .x(x - metrics.spacing.compact)
                        .y(height_ - metrics.control.menuItem)
                        .size(barWidth + metrics.spacing.section, metrics.control.indicator)
                        .text(index < static_cast<int>(labels_.size()) ? labels_[index] : "")
                        .fontSize(metrics.typography.label)
                        .lineHeight(metrics.typography.label + metrics.typography.lineGap)
                        .color(style_.label)
                        .horizontalAlign(core::HorizontalAlign::Center)
                        .build();
                }

                for (const TooltipItem& item : tooltips) {
                    components::tooltip(ui_, item.sourceId + ".tooltip")
                        .theme(tokens_)
                        .source(item.sourceId)
                        .value(item.text)
                        .anchor(item.x, item.y)
                        .bounds(width_, height_)
                        .style(tooltipStyle())
                        .build();
                }
            })
            .build();
    }

private:
    std::string dataLabel(int index) const {
        if (index >= 0 && index < static_cast<int>(labels_.size())) {
            return labels_[index];
        }
        return "D" + std::to_string(index + 1);
    }

    static std::string percent(float value) {
        return std::to_string(static_cast<int>(std::clamp(value, 0.0f, 1.0f) * 100.0f + 0.5f)) + "%";
    }

    TooltipStyle tooltipStyle() const {
        TooltipStyle result;
        result.background = style_.tooltipBackground;
        result.text = style_.tooltipText;
        result.border = style_.border;
        return result;
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    std::string title_ = "BarChart";
    std::vector<float> values_;
    std::vector<std::string> labels_;
    BarChartStyle style_;
    theme::ThemeColorTokens tokens_ = theme::dark();
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    float width_ = 206.0f;
    float height_ = 236.0f;
};

/** @brief 创建柱状图构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline BarChartBuilder barChart(core::dsl::Ui& ui, const std::string& id) {
    return BarChartBuilder(ui, id);
}

} // namespace components
