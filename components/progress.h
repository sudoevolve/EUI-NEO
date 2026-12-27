#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "core/dsl.h"

#include <algorithm>
#include <string>
#include <utility>

namespace components {

/** @brief 进度条的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct ProgressStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    ProgressStyle() : ProgressStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit ProgressStyle(const theme::ThemeColorTokens& tokens)
        : track(tokens.surfaceHover), fill(tokens.primary) {}

    /** @brief 轨道颜色。 */
    core::Color track;
    /** @brief 进度或轨道已填充部分的颜色。 */
    core::Color fill;
};

/** @brief 进度条声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class ProgressBuilder : public ComponentLayout<ProgressBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    ProgressBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~ProgressBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    ProgressBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置进度比例，钳制到 0..1。 */
    ProgressBuilder& value(float value) { value_ = std::clamp(value, 0.0f, 1.0f); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    ProgressBuilder& style(const ProgressStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    ProgressBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = ProgressStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    ProgressBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    ProgressBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float height = height_ >= 0.0f ? height_ : metrics_.control.progress;
        layoutRoot(ui_.stack(id_))
            .size(width_, height)
            .content([&] {
                ui_.rect(id_ + ".track")
                    .size(width_, height)
                    .color(style_.track)
                    .radius(height * 0.5f)
                    .build();

                ui_.rect(id_ + ".fill")
                    .size(width_ * value_, height)
                    .color(style_.fill)
                    .radius(height * 0.5f)
                    .transition(transition_)
                    .animate(core::AnimProperty::Frame | core::AnimProperty::Color)
                    .build();
            })
            .build();
    }

private:
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    ProgressStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.18f, core::Ease::OutCubic);
    float width_ = 300.0f;
    float height_ = -1.0f;
    float value_ = 0.0f;
};

/** @brief 创建进度条构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline ProgressBuilder progress(core::dsl::Ui& ui, const std::string& id) {
    return ProgressBuilder(ui, id);
}

} // namespace components
