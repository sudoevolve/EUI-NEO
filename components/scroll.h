#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "core/dsl.h"

#include <algorithm>
#include <string>
#include <utility>

namespace components {

/** @brief 滚动区域的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct ScrollStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    ScrollStyle() : ScrollStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit ScrollStyle(const theme::ThemeColorTokens& tokens) {
        track = theme::withOpacity(tokens.surfaceHover, tokens.dark ? 0.34f : 0.46f);
        thumb = theme::withOpacity(tokens.text, tokens.dark ? 0.34f : 0.28f);
        thumbHover = theme::withOpacity(tokens.text, tokens.dark ? 0.46f : 0.38f);
        thumbPressed = theme::withOpacity(tokens.primary, 0.76f);
        radius = tokens.metrics.radius.full;
    }

    /** @brief 轨道颜色。 */
    core::Color track;
    /** @brief 滚动条滑块颜色。 */
    core::Color thumb;
    /** @brief 滚动条悬停色。 */
    core::Color thumbHover;
    /** @brief 滚动条拖动色。 */
    core::Color thumbPressed;
    /** @brief 圆角逻辑半径。 */
    float radius = 999.0f;
};

/** @brief 滚动区域声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class ScrollBuilder : public ComponentLayout<ScrollBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    ScrollBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~ScrollBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    ScrollBuilder& x(float value) { x_ = value; hasX_ = true; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    ScrollBuilder& y(float value) { y_ = value; hasY_ = true; return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    ScrollBuilder& position(float xValue, float yValue) {
        x_ = xValue;
        y_ = yValue;
        hasX_ = true;
        hasY_ = true;
        return *this;
    }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    ScrollBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 指定组件复用的 Runtime 滚动状态 id。 */
    ScrollBuilder& scrollStateId(const std::string& id) { stateId_ = id; return *this; }
    /** @brief 设置纵向逻辑滚动偏移；0 表示顶部。 */
    ScrollBuilder& offset(float value) { offset_ = std::max(0.0f, value); return *this; }
    /** @brief 设置滚动视口的逻辑高度，用于计算可见比例。 */
    ScrollBuilder& viewport(float value) { viewport_ = std::max(0.0f, value); return *this; }
    /** @brief 设置完整滚动内容的逻辑高度，用于计算最大偏移和滑块比例。 */
    ScrollBuilder& content(float value) { content_ = std::max(0.0f, value); return *this; }
    /** @brief 设置数值变化的步长。 */
    ScrollBuilder& step(float value) { step_ = std::max(1.0f, value); return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    ScrollBuilder& zIndex(int value) { zIndex_ = value; return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    ScrollBuilder& style(const ScrollStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    ScrollBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = ScrollStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    ScrollBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    ScrollBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float width = width_ >= 0.0f ? width_ : metrics_.control.scrollbar;
        const float maxOffset = std::max(0.0f, content_ - viewport_);
        const bool scrollable = maxOffset > 0.0f && viewport_ > 0.0f && content_ > 0.0f;
        const float thumbHeight = scrollable
            ? std::clamp(height_ * (viewport_ / content_), std::min(height_, metrics_.control.switchHeight), height_)
            : height_;
        const float travel = std::max(0.0f, height_ - thumbHeight);
        const float currentOffset = std::clamp(offset_, 0.0f, maxOffset);
        const float scrollStep = step_ > 0.0f ? step_ : metrics_.control.control;
        const std::string runtimeStateId = stateId_.empty() ? id_ : stateId_;

        auto root = layoutRoot(ui_.stack(id_))
            .size(width, height_)
            .zIndex(zIndex_)
            .scrollState(runtimeStateId, currentOffset, maxOffset, scrollStep);
        if (hasX_) {
            root.x(x_);
        }
        if (hasY_) {
            root.y(y_);
        }
        root.content([&] {
                ui_.rect(id_ + ".track")
                    .size(width, height_)
                    .color(style_.track)
                    .radius(style_.radius)
                    .scrollState(runtimeStateId, currentOffset, maxOffset, scrollStep)
                    .build();

                ui_.rect(id_ + ".thumb")
                    .size(width, thumbHeight)
                    .states(style_.thumb, style_.thumbHover, style_.thumbPressed)
                    .radius(style_.radius)
                    .cursor(core::CursorShape::Hand)
                    .transition(transition_)
                    .animate(core::AnimProperty::Color)
                    .scrollDragFrom(runtimeStateId, travel)
                    .scrollThumbFrom(runtimeStateId, travel)
                    .transformedHitTest()
                    .build();
            })
            .build();
    }

private:
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    std::string stateId_;
    ScrollStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.12f, core::Ease::OutCubic);
    float width_ = -1.0f;
    float height_ = 180.0f;
    float viewport_ = 180.0f;
    float content_ = 180.0f;
    float offset_ = 0.0f;
    float step_ = 0.0f;
    float x_ = 0.0f;
    float y_ = 0.0f;
    bool hasX_ = false;
    bool hasY_ = false;
    int zIndex_ = 0;
};

/** @brief 创建滚动区域构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline ScrollBuilder scroll(core::dsl::Ui& ui, const std::string& id) {
    return ScrollBuilder(ui, id);
}

} // namespace components
