#pragma once

#include "components/layout.h"

#include "components/scroll.h"
#include "core/dsl.h"
#include "core/platform/platform.h"
#include "eui/signal.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>

namespace components {

/** @brief 固定行高虚拟列表声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class VirtualListBuilder : public ComponentLayout<VirtualListBuilder> {
public:
    /** @brief 按数据行索引组合虚拟行的回调。 */
    using RowCompose = std::function<void(core::dsl::Ui&, const std::string&, std::int64_t, float, float)>;

    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    VirtualListBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~VirtualListBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    VirtualListBuilder& x(float value) { x_ = value; hasX_ = true; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    VirtualListBuilder& y(float value) { y_ = value; hasY_ = true; return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    VirtualListBuilder& position(float xValue, float yValue) {
        x_ = xValue;
        y_ = yValue;
        hasX_ = true;
        hasY_ = true;
        return *this;
    }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    VirtualListBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 指定数据项总数；虚拟视图只构建可见范围。 */
    VirtualListBuilder& itemCount(std::int64_t value) { itemCount_ = std::max<std::int64_t>(0, value); return *this; }
    /** @brief 指定表格或列表每行的逻辑高度。 */
    VirtualListBuilder& rowHeight(float value) { rowHeight_ = std::max(1.0f, value); return *this; }
    /** @brief 设置纵向逻辑滚动偏移；0 表示顶部。 */
    VirtualListBuilder& offset(double value) { offset_ = std::max(0.0, value); return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    VirtualListBuilder& bind(eui::Signal<float>& signal) {
        offset(signal.get());
        floatBinding_ = true;
        onPreciseChange_.bind([&signal](double value) { signal.set(static_cast<float>(value)); });
        return *this;
    }
    /** @brief 以双精度 Signal 保存超长列表偏移，保留末尾亚行像素精度。 */
    VirtualListBuilder& bind(eui::Signal<double>& signal) {
        offset(signal.get());
        floatBinding_ = false;
        onPreciseChange_.bind([&signal](double value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置数值变化的步长。 */
    VirtualListBuilder& step(float value) { step_ = std::max(1.0f, value); return *this; }
    /** @brief 指定可见范围之外预构建的视口数量。 */
    VirtualListBuilder& overscanViewports(float value) { overscanViewports_ = std::max(0.0f, value); return *this; }
    /** @brief 设置预留滚动条槽的逻辑宽度。 */
    VirtualListBuilder& scrollbarWidth(float value) { scrollbarWidth_ = std::max(0.0f, value); return *this; }
    /** @brief 设置滚动条槽与内容之间的逻辑距离。 */
    VirtualListBuilder& scrollbarGap(float value) { scrollbarGap_ = std::max(0.0f, value); return *this; }
    /** @brief 滚动条上下留白；不改变行视口高度或可滚动的数据范围。 */
    VirtualListBuilder& scrollbarInset(float value) { scrollbarInset_ = std::max(0.0f, value); return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    VirtualListBuilder& zIndex(int value) { zIndex_ = value; return *this; }
    /** @brief 行内容依赖视口位置时，在每次滚动偏移变化后重新 compose；默认仅跨可见槽位时重建。 */
    VirtualListBuilder& composeOnScrollOffsetChange(bool value = true) { composeOnScroll_ = value; return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    VirtualListBuilder& style(const ScrollStyle& value) { scrollStyle_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    VirtualListBuilder& theme(const theme::ThemeColorTokens& tokens) {
        scrollStyle_ = ScrollStyle(tokens);
        metrics_ = tokens.metrics;
        tokens_ = tokens;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    VirtualListBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    VirtualListBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    VirtualListBuilder& onChange(std::function<void(float)> callback) {
        onChange_ = std::move(callback);
        return *this;
    }
    /** @brief 设置双精度滚动偏移变化通知。 */
    VirtualListBuilder& onPreciseChange(std::function<void(double)> callback) {
        onPreciseChange_.observe(std::move(callback));
        return *this;
    }
    /** @brief 创建横向布局构建器；id 在页面作用域内唯一且稳定。 */
    VirtualListBuilder& row(RowCompose compose) {
        row_ = std::move(compose);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float viewportWidth = std::max(0.0f, width_);
        const float viewportHeight = std::max(0.0f, height_);
        const float rowHeight = std::max(1.0f, rowHeight_);
        const double totalHeightValue = static_cast<double>(itemCount_) * static_cast<double>(rowHeight);
        const float scrollbarContentHeight = static_cast<float>(totalHeightValue);
        const double maxOffset = std::max(0.0, totalHeightValue - static_cast<double>(viewportHeight));
        const double currentOffset = std::clamp(offset_, 0.0, maxOffset);
        const double scrollOrigin = std::floor(currentOffset / static_cast<double>(rowHeight)) * rowHeight;
        const bool scrollable = maxOffset > 0.0f;
        const float scrollbarWidth = scrollbarWidth_ >= 0.0f ? scrollbarWidth_ : metrics_.control.scrollbar;
        const float scrollbarGap = scrollbarGap_ >= 0.0f ? scrollbarGap_ : metrics_.spacing.section;
        const float scrollWidth = scrollable ? scrollbarWidth : 0.0f;
        const float scrollGap = scrollable ? scrollbarGap : 0.0f;
        const float scrollInset = std::min(scrollbarInset_, viewportHeight * 0.5f);
        const float contentWidth = std::max(0.0f, viewportWidth - scrollWidth - scrollGap);
        const auto onChange = onChange_;
        const std::function<void(double)> onPreciseChange = onPreciseChange_.callback();
        const float scrollStep = step_ > 0.0f ? step_ : metrics_.spacing.overlay;

        const float overscanPixels = viewportHeight * overscanViewports_;
        const double firstPixel = std::max(0.0, static_cast<double>(currentOffset) - static_cast<double>(overscanPixels));
        const double lastPixel = std::min(totalHeightValue,
                                          static_cast<double>(currentOffset) +
                                              static_cast<double>(viewportHeight) +
                                              static_cast<double>(overscanPixels));
        const std::int64_t firstIndex = itemCount_ > 0
            ? std::clamp<std::int64_t>(
                  static_cast<std::int64_t>(std::floor(firstPixel / static_cast<double>(rowHeight))),
                  0,
                  itemCount_ - 1)
            : 0;
        const std::int64_t lastIndex = itemCount_ > 0
            ? std::clamp<std::int64_t>(
                  static_cast<std::int64_t>(std::ceil(lastPixel / static_cast<double>(rowHeight))) + 1,
                  firstIndex,
                  itemCount_)
            : 0;
        const std::int64_t itemCount = itemCount_;
        const auto firstIndexForOffset = [rowHeight, overscanPixels, itemCount](double offset) {
            const double totalHeight = static_cast<double>(itemCount) * static_cast<double>(rowHeight);
            const double firstPixel = std::max(0.0, static_cast<double>(offset) - static_cast<double>(overscanPixels));
            if (itemCount <= 0 || totalHeight <= 0.0) {
                return static_cast<std::int64_t>(0);
            }
            return std::clamp<std::int64_t>(
                static_cast<std::int64_t>(std::floor(firstPixel / static_cast<double>(rowHeight))),
                0,
                itemCount - 1);
        };
        auto root = layoutRoot(ui_.stack(id_))
            .size(viewportWidth, viewportHeight)
            .zIndex(zIndex_)
            .clip()
            .composeOnScrollOffsetChange(composeOnScroll_)
            .scrollState(id_, currentOffset, maxOffset, scrollStep);
        const auto notify = [onChange, onPreciseChange, firstIndex, firstIndexForOffset](double value) {
            if (onPreciseChange) onPreciseChange(value);
            if (onChange) onChange(static_cast<float>(value));
            // The runtime translates the window until the visible slots change.
            if (firstIndexForOffset(value) != firstIndex) core::platform::requestUiUpdate();
        };
        if ((floatBinding_ && !onPreciseChange_.hasObserver()) || (onChange && !onPreciseChange)) {
            root.onScrollOffsetChanged(notify);
        } else {
            root.onPreciseScrollOffsetChanged(notify);
        }
        if (hasX_) {
            root.x(x_);
        }
        if (hasY_) {
            root.y(y_);
        }
        root.content([&] {
                ui_.stack(id_ + ".window")
                    .size(contentWidth, viewportHeight)
                    .scrollContentFrom(id_, scrollOrigin)
                    .dirtyKey(id_ + ".virtual")
                    .content([&] {
                        if (!row_) {
                            return;
                        }
                        std::int64_t slot = 0;
                        for (std::int64_t index = firstIndex; index < lastIndex; ++index) {
                            const std::string rowId = id_ + ".slot." + std::to_string(slot);
                            const double absoluteY = static_cast<double>(index) * static_cast<double>(rowHeight);
                            ui_.stack(rowId)
                                .y(static_cast<float>(absoluteY - scrollOrigin))
                                .size(contentWidth, rowHeight)
                                .content([&] {
                                    ui_.componentContent(row_, ui_, rowId, index, contentWidth, rowHeight);
                                })
                                .build();
                            ++slot;
                        }
                    })
                    .build();

                if (scrollable) {
                    components::scroll(ui_, id_ + ".scroll")
                        .theme(tokens_)
                        .style(scrollStyle_)
                        .scrollStateId(id_)
                        .x(std::max(0.0f, viewportWidth - scrollWidth))
                        .y(scrollInset)
                        .size(scrollWidth, std::max(0.0f, viewportHeight - 2.0f * scrollInset))
                        .viewport(viewportHeight)
                        .content(scrollbarContentHeight)
                        .offset(static_cast<float>(currentOffset))
                        .step(scrollStep)
                        .zIndex(zIndex_ + 1)
                        .transition(transition_)
                        .build();
                }
            })
            .build();
    }

private:
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    ScrollStyle scrollStyle_;
    theme::ThemeMetricTokens metrics_;
    theme::ThemeColorTokens tokens_ = theme::dark();
    core::Transition transition_ = core::Transition::make(0.12f, core::Ease::OutCubic);
    bool floatBinding_ = false;
    std::function<void(float)> onChange_;
    eui::detail::BoundCallback<double> onPreciseChange_;
    RowCompose row_;
    std::int64_t itemCount_ = 0;
    float width_ = 320.0f;
    float height_ = 220.0f;
    float rowHeight_ = 36.0f;
    double offset_ = 0.0;
    float step_ = 0.0f;
    float overscanViewports_ = 1.0f;
    float scrollbarWidth_ = -1.0f;
    float scrollbarGap_ = -1.0f;
    float scrollbarInset_ = 0.0f;
    float x_ = 0.0f;
    float y_ = 0.0f;
    bool hasX_ = false;
    bool hasY_ = false;
    int zIndex_ = 0;
    bool composeOnScroll_ = false;
};

/** @brief 创建固定行高虚拟列表构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline VirtualListBuilder virtualList(core::dsl::Ui& ui, const std::string& id) {
    return VirtualListBuilder(ui, id);
}

} // namespace components
