#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "core/dsl.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>

namespace components {

/** @brief 卡片容器的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct CardStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    CardStyle() : CardStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit CardStyle(const theme::ThemeColorTokens& tokens) {
        color = theme::pageVisuals(tokens).cardColor;
        border = theme::border(tokens, 1.0f, 0.72f);
        shadow = theme::panelShadow(tokens);
        radius = theme::pageVisuals(tokens).sectionRounding;
        inset = tokens.metrics.spacing.large;
    }

    /** @brief RGBA 绘制颜色。 */
    core::Color color;
    /** @brief 线性渐变填充配置。 */
    core::Gradient gradient;
    /** @brief 边框样式或颜色。 */
    core::Border border;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 圆角逻辑半径。 */
    float radius = 14.0f;
    /** @brief 不透明度，0 为透明、1 为不透明。 */
    float opacity = 1.0f;
    /** @brief 边缘与内容的逻辑内缩距离。 */
    float inset = 20.0f;
};

/** @brief 卡片容器声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class CardBuilder : public ComponentLayout<CardBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    CardBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~CardBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    CardBuilder& x(float value) { x_ = value; hasX_ = true; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    CardBuilder& y(float value) { y_ = value; hasY_ = true; return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    CardBuilder& position(float xValue, float yValue) {
        x_ = xValue;
        y_ = yValue;
        hasX_ = true;
        hasY_ = true;
        return *this;
    }
    /** @brief 指定固定逻辑宽度，不自动裁剪超出的绘制内容。 */
    CardBuilder& width(float value) { width_ = core::SizeValue::fixed(std::max(0.0f, value)); return *this; }
    /** @brief 指定宽度尺寸策略：固定、包裹内容或填充父布局。 */
    CardBuilder& width(core::SizeValue value) { width_ = value; return *this; }
    /** @brief 指定固定逻辑高度，不自动裁剪超出的绘制内容。 */
    CardBuilder& height(float value) { height_ = core::SizeValue::fixed(std::max(0.0f, value)); return *this; }
    /** @brief 指定高度尺寸策略：固定、包裹内容或填充父布局。 */
    CardBuilder& height(core::SizeValue value) { height_ = value; return *this; }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    CardBuilder& size(float width, float height) {
        width_ = core::SizeValue::fixed(std::max(0.0f, width));
        height_ = core::SizeValue::fixed(std::max(0.0f, height));
        return *this;
    }
    /** @brief 按子内容测量高度，保留已设置的宽度。 */
    CardBuilder& wrapContentHeight() { height_ = core::SizeValue::wrapContent(); return *this; }
    /** @brief 设置内边距；四边使用同一逻辑距离。 */
    CardBuilder& padding(float value) { style_.inset = std::max(0.0f, value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    CardBuilder& style(const CardStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    CardBuilder& theme(const theme::ThemeColorTokens& tokens) { style_ = CardStyle(tokens); return *this; }
    /** @brief 指定当前图元颜色；分量使用 0..1 的 RGBA。 */
    CardBuilder& color(const core::Color& value) { style_.color = value; return *this; }
    /** @brief 设置圆角的逻辑半径。 */
    CardBuilder& radius(float value) { style_.radius = std::max(0.0f, value); return *this; }
    /** @brief 设置边框宽度与颜色；宽度使用逻辑单位。 */
    CardBuilder& border(float width, const core::Color& color) { style_.border = {std::max(0.0f, width), color}; return *this; }
    /** @brief 设置外阴影；模糊、偏移与扩张均使用逻辑单位。 */
    CardBuilder& shadow(const core::Shadow& value) { style_.shadow = value; return *this; }
    /** @brief 设置不透明度；0 为透明，1 为完全不透明。 */
    CardBuilder& opacity(float value) { style_.opacity = std::clamp(value, 0.0f, 1.0f); return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    CardBuilder& zIndex(int value) { zIndex_ = value; return *this; }

    /** @brief 注册子内容组合函数；捕获的引用须在函数执行时仍有效。 */
    template <typename ComposeFn>
    CardBuilder& content(ComposeFn&& compose) {
        content_ = std::forward<ComposeFn>(compose);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const bool fixedWidth = width_.mode == core::SizeMode::Fixed;
        const bool fixedHeight = height_.mode == core::SizeMode::Fixed;
        const float contentWidth = fixedWidth ? std::max(0.0f, width_.value - style_.inset * 2.0f) : 0.0f;
        const float contentHeight = fixedHeight ? std::max(0.0f, height_.value - style_.inset * 2.0f) : 0.0f;
        const core::SizeValue backgroundWidth = fixedWidth ? core::SizeValue::fixed(width_.value) : core::SizeValue::fill();
        const core::SizeValue backgroundHeight = fixedHeight ? core::SizeValue::fixed(height_.value) : core::SizeValue::fill();

        auto root = layoutRoot(ui_.stack(id_))
            .width(width_)
            .height(height_)
            .zIndex(zIndex_);
        if (hasX_) {
            root.x(x_);
        }
        if (hasY_) {
            root.y(y_);
        }
        root.content([&] {
                ui_.rect(id_ + ".bg")
                    .size(backgroundWidth, backgroundHeight)
                    .color(style_.color)
                    .gradient(style_.gradient)
                    .radius(style_.radius)
                    .border(style_.border)
                    .shadow(style_.shadow)
                    .opacity(style_.opacity)
                    .build();

                auto content = ui_.stack(id_ + ".content")
                    .position(style_.inset, style_.inset)
                    .width(fixedWidth ? core::SizeValue::fixed(contentWidth) : core::SizeValue::fill())
                    .height(fixedHeight ? core::SizeValue::fixed(contentHeight) : core::SizeValue::wrapContent())
                    .margin(0.0f, 0.0f, style_.inset, style_.inset);
                content.content([&] {
                    if (content_) {
                        ui_.componentContent(content_);
                    }
                }).build();
            })
            .build();
    }

private:
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    CardStyle style_;
    std::function<void()> content_;
    core::SizeValue width_ = core::SizeValue::fixed(320.0f);
    core::SizeValue height_ = core::SizeValue::wrapContent();
    float x_ = 0.0f;
    float y_ = 0.0f;
    bool hasX_ = false;
    bool hasY_ = false;
    int zIndex_ = 0;
};

/** @brief 创建卡片容器构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline CardBuilder card(core::dsl::Ui& ui, const std::string& id) {
    return CardBuilder(ui, id);
}

} // namespace components
