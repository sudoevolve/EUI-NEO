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
#include <vector>

namespace components {

/** @brief 虚拟瀑布流声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class VirtualMasonryBuilder : public ComponentLayout<VirtualMasonryBuilder> {
public:
    /** @brief 返回数据项目逻辑高度的测量回调。 */
    using ItemHeight = std::function<float(std::int64_t, float)>;
    /** @brief 按可见数据索引组合项目的回调；由虚拟视图调用。 */
    using ItemCompose = std::function<void(core::dsl::Ui&, const std::string&, std::int64_t, float, float)>;

    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    VirtualMasonryBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~VirtualMasonryBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    VirtualMasonryBuilder& x(float value) { x_ = value; hasX_ = true; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    VirtualMasonryBuilder& y(float value) { y_ = value; hasY_ = true; return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    VirtualMasonryBuilder& position(float xValue, float yValue) {
        x_ = xValue;
        y_ = yValue;
        hasX_ = true;
        hasY_ = true;
        return *this;
    }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    VirtualMasonryBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 指定数据项总数；虚拟视图只构建可见范围。 */
    VirtualMasonryBuilder& itemCount(std::int64_t value) { itemCount_ = std::max<std::int64_t>(0, value); return *this; }
    /** @brief 指定瀑布流列数；各项按高度分配到列。 */
    VirtualMasonryBuilder& columns(int value) { columns_ = std::max(1, value); return *this; }
    /** @brief 指定同一布局行或列中相邻内容的逻辑间距。 */
    VirtualMasonryBuilder& gap(float value) { gap_ = std::max(0.0f, value); return *this; }
    /** @brief 设置纵向逻辑滚动偏移；0 表示顶部。 */
    VirtualMasonryBuilder& offset(float value) { offset_ = std::max(0.0f, value); return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    VirtualMasonryBuilder& bind(eui::Signal<float>& signal) {
        offset(signal.get());
        onChange_.bind([&signal](float value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置数值变化的步长。 */
    VirtualMasonryBuilder& step(float value) { step_ = std::max(1.0f, value); return *this; }
    /** @brief 指定可见范围之外预构建的视口数量。 */
    VirtualMasonryBuilder& overscanViewports(float value) { overscanViewports_ = std::max(0.0f, value); return *this; }
    /** @brief 用视口高度倍数指定触发末尾加载的距离。 */
    VirtualMasonryBuilder& endReachedThresholdViewports(float value) {
        endReachedThresholdViewports_ = std::max(0.0f, value);
        return *this;
    }
    /** @brief 设置预留滚动条槽的逻辑宽度。 */
    VirtualMasonryBuilder& scrollbarWidth(float value) { scrollbarWidth_ = std::max(0.0f, value); return *this; }
    /** @brief 设置滚动条槽与内容之间的逻辑距离。 */
    VirtualMasonryBuilder& scrollbarGap(float value) { scrollbarGap_ = std::max(0.0f, value); return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    VirtualMasonryBuilder& zIndex(int value) { zIndex_ = value; return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    VirtualMasonryBuilder& style(const ScrollStyle& value) { scrollStyle_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    VirtualMasonryBuilder& theme(const theme::ThemeColorTokens& tokens) {
        scrollStyle_ = ScrollStyle(tokens);
        metrics_ = tokens.metrics;
        tokens_ = tokens;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    VirtualMasonryBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    VirtualMasonryBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    VirtualMasonryBuilder& onChange(std::function<void(float)> callback) {
        onChange_.observe(std::move(callback));
        return *this;
    }
    /** @brief 注册接近末尾时的加载通知，适合分页追加数据。 */
    VirtualMasonryBuilder& onEndReached(std::function<void()> callback) {
        onEndReached_ = std::move(callback);
        return *this;
    }
    /** @brief 设置按项目索引返回逻辑高度的测量回调。 */
    VirtualMasonryBuilder& itemHeight(ItemHeight callback) {
        itemHeight_ = std::move(callback);
        return *this;
    }
    /** @brief 注册按数据索引构建单个可见项的回调；复用 id 时不要把视口槽位当业务 key。 */
    VirtualMasonryBuilder& item(ItemCompose compose) {
        item_ = std::move(compose);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float viewportWidth = std::max(0.0f, width_);
        const float viewportHeight = std::max(0.0f, height_);
        const float scrollbarWidth = scrollbarWidth_ >= 0.0f ? scrollbarWidth_ : metrics_.control.scrollbar;
        const float scrollbarGap = scrollbarGap_ >= 0.0f ? scrollbarGap_ : metrics_.spacing.section;

        Layout layout = makeLayout(viewportWidth);
        bool scrollable = layout.totalHeight > viewportHeight;
        const float scrollWidth = scrollable ? scrollbarWidth : 0.0f;
        const float scrollGap = scrollable ? scrollbarGap : 0.0f;
        float contentWidth = std::max(0.0f, viewportWidth - scrollWidth - scrollGap);
        if (scrollable && std::fabs(contentWidth - viewportWidth) > 0.01f) {
            layout = makeLayout(contentWidth);
            scrollable = layout.totalHeight > viewportHeight;
            if (!scrollable) {
                contentWidth = viewportWidth;
                layout = makeLayout(contentWidth);
            }
        }

        const float maxOffset = std::max(0.0f, layout.totalHeight - viewportHeight);
        const float currentOffset = std::clamp(offset_, 0.0f, maxOffset);
        const float scrollStep = step_ > 0.0f ? step_ : metrics_.spacing.overlay;
        const float overscan = viewportHeight * overscanViewports_;
        const float visibleTop = std::max(0.0f, currentOffset - overscan);
        const float visibleBottom = currentOffset + viewportHeight + overscan;
        const float endThreshold = viewportHeight * endReachedThresholdViewports_;
        const std::function<void(float)> onChange = onChange_.callback();
        const std::function<void()> onEndReached = onEndReached_;
        std::int64_t& lastAutoEndCount = ui_.state<std::int64_t>(id_ + ".end.count");
        if (onEndReached && itemCount_ > 0 && maxOffset - currentOffset <= endThreshold &&
            lastAutoEndCount != itemCount_) {
            lastAutoEndCount = itemCount_;
            onEndReached();
        }

        auto root = layoutRoot(ui_.stack(id_))
            .size(viewportWidth, viewportHeight)
            .zIndex(zIndex_)
            .clip()
            .scrollState(id_, currentOffset, maxOffset, scrollStep)
            .composeOnScrollOffsetChange()
            .onScrollOffsetChanged([onChange, onEndReached, maxOffset, endThreshold](float value) {
                if (onChange) {
                    onChange(value);
                }
                if (onEndReached && maxOffset - value <= endThreshold) {
                    onEndReached();
                }
                core::platform::requestUiUpdate();
            });
        if (hasX_) {
            root.x(x_);
        }
        if (hasY_) {
            root.y(y_);
        }
        root.content([&] {
                ui_.stack(id_ + ".window")
                    .size(contentWidth, viewportHeight)
                    .dirtyKey(id_ + ".virtual")
                    .content([&] {
                        if (!item_) {
                            return;
                        }
                        for (std::size_t index = 0; index < layout.items.size(); ++index) {
                            const ItemFrame& frame = layout.items[index];
                            if (frame.y + frame.height < visibleTop || frame.y > visibleBottom) {
                                continue;
                            }
                            const std::string itemId = id_ + ".item." + std::to_string(index);
                            ui_.stack(itemId)
                                .position(frame.x, frame.y - currentOffset)
                                .size(frame.width, frame.height)
                                .content([&] {
                                    ui_.componentContent(item_, ui_, itemId, static_cast<std::int64_t>(index), frame.width, frame.height);
                                })
                                .build();
                        }
                    })
                    .build();

                if (scrollable) {
                    components::scroll(ui_, id_ + ".scroll")
                        .theme(tokens_)
                        .style(scrollStyle_)
                        .scrollStateId(id_)
                        .x(std::max(0.0f, viewportWidth - scrollbarWidth))
                        .size(scrollbarWidth, viewportHeight)
                        .viewport(viewportHeight)
                        .content(layout.totalHeight)
                        .offset(currentOffset)
                        .step(scrollStep)
                        .zIndex(zIndex_ + 1)
                        .transition(transition_)
                        .build();
                }
            })
            .build();
    }

private:
    struct ItemFrame {
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
    };

    struct Layout {
        std::vector<ItemFrame> items;
        float totalHeight = 0.0f;
    };

    Layout makeLayout(float contentWidth) const {
        Layout layout;
        if (itemCount_ <= 0 || contentWidth <= 0.0f) {
            return layout;
        }

        const int columnCount = std::max(1, columns_);
        const float totalGap = gap_ * static_cast<float>(columnCount - 1);
        const float itemWidth = std::max(1.0f, (contentWidth - totalGap) / static_cast<float>(columnCount));
        std::vector<float> columnHeights(static_cast<std::size_t>(columnCount), 0.0f);
        layout.items.reserve(static_cast<std::size_t>(itemCount_));

        for (std::int64_t index = 0; index < itemCount_; ++index) {
            int column = 0;
            for (int candidate = 1; candidate < columnCount; ++candidate) {
                if (columnHeights[static_cast<std::size_t>(candidate)] < columnHeights[static_cast<std::size_t>(column)]) {
                    column = candidate;
                }
            }
            const float height = std::max(1.0f, itemHeight_ ? itemHeight_(index, itemWidth) : itemWidth);
            const float x = static_cast<float>(column) * (itemWidth + gap_);
            const float y = columnHeights[static_cast<std::size_t>(column)];
            layout.items.push_back({x, y, itemWidth, height});
            columnHeights[static_cast<std::size_t>(column)] = y + height + gap_;
        }

        for (float height : columnHeights) {
            layout.totalHeight = std::max(layout.totalHeight, height);
        }
        layout.totalHeight = std::max(0.0f, layout.totalHeight - gap_);
        return layout;
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    ScrollStyle scrollStyle_;
    theme::ThemeMetricTokens metrics_;
    theme::ThemeColorTokens tokens_ = theme::dark();
    core::Transition transition_ = core::Transition::make(0.12f, core::Ease::OutCubic);
    ItemHeight itemHeight_;
    ItemCompose item_;
    eui::detail::BoundCallback<float> onChange_;
    std::function<void()> onEndReached_;
    std::int64_t itemCount_ = 0;
    int columns_ = 1;
    float width_ = 320.0f;
    float height_ = 220.0f;
    float gap_ = 0.0f;
    float offset_ = 0.0f;
    float step_ = 0.0f;
    float overscanViewports_ = 1.0f;
    float endReachedThresholdViewports_ = 1.0f;
    float scrollbarWidth_ = -1.0f;
    float scrollbarGap_ = -1.0f;
    float x_ = 0.0f;
    float y_ = 0.0f;
    bool hasX_ = false;
    bool hasY_ = false;
    int zIndex_ = 0;
};

/** @brief 创建虚拟瀑布流构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline VirtualMasonryBuilder virtualMasonry(core::dsl::Ui& ui, const std::string& id) {
    return VirtualMasonryBuilder(ui, id);
}

} // namespace components
