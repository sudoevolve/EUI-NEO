#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "components/tooltip.h"
#include "core/dsl.h"

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace components {

/** @brief 饼图的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct PieChartStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    PieChartStyle() : PieChartStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit PieChartStyle(const theme::ThemeColorTokens& tokens) {
        background = tokens.surface;
        title = tokens.text;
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

/** @brief 饼图声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class PieChartBuilder : public ComponentLayout<PieChartBuilder> {
    struct TooltipItem {
        std::string sourceId;
        std::string text;
        float x = 0.0f;
        float y = 0.0f;
    };

public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    PieChartBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~PieChartBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    PieChartBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置窗口或组件标题文本。 */
    PieChartBuilder& title(const std::string& value) { title_ = value; return *this; }
    /** @brief 提供图表数据值；顺序与标签一致。 */
    PieChartBuilder& values(std::vector<float> value) { values_ = std::move(value); return *this; }
    /** @brief 设置与数据项对应的显示标签。 */
    PieChartBuilder& labels(std::vector<std::string> value) { labels_ = std::move(value); return *this; }
    /** @brief 设置数据项配色或控件状态色。 */
    PieChartBuilder& colors(std::vector<core::Color> value) { style_.palette = std::move(value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    PieChartBuilder& style(const PieChartStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    PieChartBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = PieChartStyle(tokens);
        tokens_ = tokens;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    PieChartBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const theme::ThemeMetricTokens& metrics = tokens_.metrics;
        const float titleX = metrics.spacing.large;
        const float pieSize = std::max(96.0f, std::min(width_ - 48.0f, height_ - 82.0f));
        const float pieX = (width_ - pieSize) * 0.5f;
        const float pieY = 70.0f;
        if (values_.empty()) {
            values_ = {0.42f, 0.24f, 0.18f, 0.16f};
        }
        if (labels_.empty()) {
            labels_ = {"Blue", "Green", "Orange", "Pink"};
        }
        AnimState& anim = ui_.state<AnimState>(id_ + ".anim");
        syncAnimation(anim);
        const std::vector<float>& displayValues = anim.display;
        const float total = valueTotal(displayValues);
        float startAngle = -1.57079632679f;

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

                std::vector<TooltipItem> tooltips;
                tooltips.reserve(values_.size());
                for (int index = 0; index < static_cast<int>(displayValues.size()); ++index) {
                    const float amount = total > 0.0f ? std::max(0.0f, displayValues[index]) / total : 0.0f;
                    const float sweep = amount * 6.28318530718f;
                    const float endAngle = startAngle + sweep;
                    const core::Color color = sliceColor(index);
                    const std::string sliceId = id_ + ".slice." + std::to_string(index);

                    ui_.polygon(sliceId)
                        .x(pieX)
                        .y(pieY)
                        .size(pieSize, pieSize)
                        .points(slicePoints(pieSize, startAngle, endAngle))
                        .states(color,
                                core::mixColor(color, theme::color(1.0f, 1.0f, 1.0f), 0.18f),
                                core::mixColor(color, theme::color(0.0f, 0.0f, 0.0f), 0.12f))
                        .instantStates()
                        .transition(transition_)
                        .build();

                    const core::Vec2 anchor = sliceAnchor(pieX, pieY, pieSize, (startAngle + endAngle) * 0.5f);
                    tooltips.push_back({sliceId, dataLabel(index) + "  " + percent(amount), anchor.x, anchor.y});
                    startAngle = endAngle;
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

                if (anim.animating) {
                    ui_.stack(id_ + ".animator")
                        .size(0.0f, 0.0f)
                        .onTimer(0.016f, [] {})
                        .build();
                }
            })
            .build();
    }

private:
    struct AnimState {
        std::vector<float> display;
        std::vector<float> target;
        bool animating = false;
    };

    static bool closeValues(const std::vector<float>& left, const std::vector<float>& right) {
        if (left.size() != right.size()) {
            return false;
        }
        for (std::size_t i = 0; i < left.size(); ++i) {
            if (std::fabs(left[i] - right[i]) > 0.001f) {
                return false;
            }
        }
        return true;
    }

    void syncAnimation(AnimState& anim) const {
        if (anim.display.size() != values_.size()) {
            anim.display = values_;
            anim.target = values_;
            anim.animating = false;
            return;
        }

        if (!closeValues(anim.target, values_)) {
            anim.target = values_;
            anim.animating = true;
        }

        if (!anim.animating) {
            return;
        }

        bool moving = false;
        for (std::size_t i = 0; i < anim.display.size(); ++i) {
            const float next = anim.display[i] + (anim.target[i] - anim.display[i]) * 0.20f;
            if (std::fabs(next - anim.target[i]) > 0.002f) {
                anim.display[i] = next;
                moving = true;
            } else {
                anim.display[i] = anim.target[i];
            }
        }
        anim.animating = moving;
    }

    static float valueTotal(const std::vector<float>& values) {
        float total = 0.0f;
        for (float value : values) {
            total += std::max(0.0f, value);
        }
        return total;
    }

    core::Color sliceColor(int index) const {
        if (style_.palette.empty()) {
            return theme::color(0.22f, 0.50f, 0.88f);
        }
        return style_.palette[index % static_cast<int>(style_.palette.size())];
    }

    static std::vector<core::Vec2> slicePoints(float size, float startAngle, float endAngle) {
        const float radius = size * 0.5f;
        const core::Vec2 center{radius, radius};
        const float sweep = std::max(0.0f, endAngle - startAngle);
        const int steps = std::max(2, static_cast<int>(std::ceil(sweep / 6.28318530718f * 56.0f)));
        std::vector<core::Vec2> points;
        points.reserve(static_cast<std::size_t>(steps) + 2u);
        points.push_back(center);
        for (int step = 0; step <= steps; ++step) {
            const float t = static_cast<float>(step) / static_cast<float>(steps);
            const float angle = startAngle + sweep * t;
            points.push_back({
                center.x + std::cos(angle) * radius,
                center.y + std::sin(angle) * radius
            });
        }
        return points;
    }

    static core::Vec2 sliceAnchor(float pieX, float pieY, float pieSize, float angle) {
        const float radius = pieSize * 0.33f;
        return {
            pieX + pieSize * 0.5f + std::cos(angle) * radius,
            pieY + pieSize * 0.5f + std::sin(angle) * radius
        };
    }

    std::string dataLabel(int index) const {
        if (index >= 0 && index < static_cast<int>(labels_.size())) {
            return labels_[index];
        }
        return "S" + std::to_string(index + 1);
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
    std::string title_ = "PieChart";
    std::vector<float> values_;
    std::vector<std::string> labels_;
    PieChartStyle style_;
    theme::ThemeColorTokens tokens_ = theme::dark();
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    float width_ = 206.0f;
    float height_ = 236.0f;
};

/** @brief 创建饼图构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline PieChartBuilder pieChart(core::dsl::Ui& ui, const std::string& id) {
    return PieChartBuilder(ui, id);
}

} // namespace components
