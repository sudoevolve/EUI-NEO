#pragma once

#include "components/layout.h"

#include "components/scroll.h"
#include "core/dsl.h"
#include "eui/signal.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace components {

/** @brief 按内容测量的滚动视图声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class ScrollViewBuilder : public ComponentLayout<ScrollViewBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    ScrollViewBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~ScrollViewBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    ScrollViewBuilder& x(float value) { x_ = value; hasX_ = true; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    ScrollViewBuilder& y(float value) { y_ = value; hasY_ = true; return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    ScrollViewBuilder& position(float xValue, float yValue) {
        x_ = xValue;
        y_ = yValue;
        hasX_ = true;
        hasY_ = true;
        return *this;
    }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    ScrollViewBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置纵向逻辑滚动偏移；0 表示顶部。 */
    ScrollViewBuilder& offset(float value) { offset_ = std::max(0.0f, value); return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    ScrollViewBuilder& bind(eui::Signal<float>& signal) {
        offset(signal.get());
        onChange_.bind([&signal](float value) { signal.set(value); });
        return *this;
    }
    /** @brief 指定同一布局行或列中相邻内容的逻辑间距。 */
    ScrollViewBuilder& gap(float value) { gap_ = std::max(0.0f, value); return *this; }
    /** @brief 设置数值变化的步长。 */
    ScrollViewBuilder& step(float value) { step_ = std::max(1.0f, value); return *this; }
    /** @brief 设置预留滚动条槽的逻辑宽度。 */
    ScrollViewBuilder& scrollbarWidth(float value) { scrollbarWidth_ = std::max(0.0f, value); return *this; }
    /** @brief 设置滚动条槽与内容之间的逻辑距离。 */
    ScrollViewBuilder& scrollbarGap(float value) { scrollbarGap_ = std::max(0.0f, value); return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    ScrollViewBuilder& zIndex(int value) { zIndex_ = value; return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    ScrollViewBuilder& style(const ScrollStyle& value) { scrollStyle_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    ScrollViewBuilder& theme(const theme::ThemeColorTokens& tokens) {
        scrollStyle_ = ScrollStyle(tokens);
        metrics_ = tokens.metrics;
        tokens_ = tokens;
        return *this;
    }
    /** @brief 指定滚动内容测量缓存键；内容尺寸变化时更新此键。 */
    ScrollViewBuilder& contentKey(std::string value) { contentKey_ = std::move(value); return *this; }
    /** @brief 提供已知的完整内容逻辑高度，跳过测量组合；负值或非有限值恢复自动测量。 */
    ScrollViewBuilder& contentHeight(float value) {
        contentHeight_ = std::isfinite(value) && value >= 0 ? value : -1.0f;
        return *this;
    }
    /** @brief 滚动时重新组合视口内容；用于 Markdown 视口裁剪等依赖当前 offset 的内容。 */
    ScrollViewBuilder& composeOnScrollOffsetChange(bool value = true) {
        composeOnScroll_ = value;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    ScrollViewBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    ScrollViewBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    ScrollViewBuilder& onChange(std::function<void(float)> callback) {
        onChange_.observe(std::move(callback));
        return *this;
    }

    /** @brief 单参数 (Ui&) 仅组合一次，三参数 (Ui&, width, height) 可根据可用宽度调整内容。 */
    template <typename ComposeFn>
    ScrollViewBuilder& content(ComposeFn&& compose) {
        if constexpr (std::is_invocable_v<ComposeFn&, core::dsl::Ui&, float, float>) {
            widthDependent_ = true;
            content_ = std::forward<ComposeFn>(compose);
        } else {
            widthDependent_ = false;
            content_ = [fn = std::forward<ComposeFn>(compose)](core::dsl::Ui& ui, float, float) mutable { fn(ui); };
        }
        return *this;
    }

    /** @brief 始终留出滚动条空间，让依赖宽度的内容也只组合一次。 */
    ScrollViewBuilder& reserveScrollbar(bool value = true) { reserveScrollbar_ = value; return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        MeasureCache* cache = contentHeight_ >= 0 || contentKey_.empty() ? nullptr : &ui_.state<MeasureCache>(id_ + ".measure");
        const float scrollWidth = scrollbarWidth_ >= 0.0f ? scrollbarWidth_ : metrics_.control.scrollbar;
        const float scrollbarGap = scrollbarGap_ >= 0.0f ? scrollbarGap_ : metrics_.spacing.section;
        const float narrow = std::max(0.0f, width_ - scrollWidth - scrollbarGap);
        bool reserve = reserveScrollbar_ || contentHeight_ > height_;
        if (!reserve && widthDependent_ && contentHeight_ < 0 && narrow < width_)
            reserve = cachedHeight(cache, width_, false) > height_;
        const float contentWidth = reserve ? narrow : width_;
        const std::function<void(float)> onChange = onChange_.callback();
        const float scrollStep = step_ > 0.0f ? step_ : metrics_.spacing.overlay;

        auto root = layoutRoot(ui_.stack(id_))
            .size(width_, height_)
            .zIndex(zIndex_)
            .clip()
            .composeOnScrollOffsetChange(composeOnScroll_)
            .onScrollOffsetChanged(onChange);
        if (hasX_) {
            root.x(x_);
        }
        if (hasY_) {
            root.y(y_);
        }
        root.content([&] {
                auto column = ui_.column(id_ + ".content")
                    .width(contentWidth)
                    .height(core::SizeValue::wrapContent())
                    .gap(gap_)
                    .scrollContentFrom(id_)
                    .content([&] {
                        if (content_) {
                            ui_.componentContent(content_, ui_, contentWidth, height_);
                        }
                    });
                float contentHeight = contentHeight_ >= 0 ? contentHeight_ : cachedHeight(cache, contentWidth, true);
                if (!reserve && !widthDependent_ && contentHeight > height_ && narrow < width_) {
                    column.width(narrow);
                    contentHeight = cachedHeight(cache, narrow, true);
                }
                column.build();
                const float maxOffset = std::max(0.0f, contentHeight - height_);
                const float currentOffset = std::clamp(offset_, 0.0f, maxOffset);
                root.scrollState(id_, currentOffset, maxOffset, scrollStep);
                if (maxOffset > 0) {
                    components::scroll(ui_, id_ + ".scroll")
                        .theme(tokens_)
                        .style(scrollStyle_)
                        .scrollStateId(id_)
                        .x(std::max(0.0f, width_ - scrollWidth))
                        .size(scrollWidth, height_)
                        .viewport(height_)
                        .content(contentHeight)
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
    struct MeasureCache {
        struct Entry {
            float width = -1.0f;
            float viewportHeight = -1.0f;
            float gap = -1.0f;
            float height = 0.0f;
            std::string contentKey;
        };

        std::vector<Entry> entries;
    };

    float cachedHeight(MeasureCache* cache, float contentWidth, bool declared) const {
        const float viewportHeight = height_;
        if (cache) for (const MeasureCache::Entry& entry : cache->entries) {
            if (closeEnough(entry.width, contentWidth) &&
                closeEnough(entry.viewportHeight, viewportHeight) &&
                closeEnough(entry.gap, gap_) &&
                entry.contentKey == contentKey_) {
                return entry.height;
            }
        }

        const float height = declared ? std::max(height_, ui_.measureHeight(id_ + ".content", contentWidth))
                                      : measureContentHeight(contentWidth, viewportHeight);
        if (cache) {
            if (cache->entries.size() >= 4) cache->entries.erase(cache->entries.begin());
            cache->entries.push_back({contentWidth, viewportHeight, gap_, height, contentKey_});
        }
        return height;
    }

    static bool closeEnough(float left, float right) {
        return std::fabs(left - right) <= 0.5f;
    }

    float measureContentHeight(float contentWidth, float viewportHeight) const {
        if (!content_) {
            return viewportHeight;
        }

        core::dsl::Ui measureUi;
        measureUi.begin(id_ + ".measure");
        measureUi.column("content")
            .width(contentWidth)
            .height(core::SizeValue::wrapContent())
            .gap(gap_)
            .content([&] {
                content_(measureUi, contentWidth, viewportHeight);
            })
            .build();
        measureUi.end();
        measureUi.layout(contentWidth, 0.0f);
        const core::dsl::Element* content = measureUi.find("content");
        if (content == nullptr) {
            return viewportHeight;
        }
        return std::max(viewportHeight, content->frame.height);
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    ScrollStyle scrollStyle_;
    theme::ThemeMetricTokens metrics_;
    theme::ThemeColorTokens tokens_ = theme::dark();
    core::Transition transition_ = core::Transition::make(0.12f, core::Ease::OutCubic);
    eui::detail::BoundCallback<float> onChange_;
    std::function<void(core::dsl::Ui&, float, float)> content_;
    std::string contentKey_;
    float width_ = 320.0f;
    float height_ = 220.0f;
    float offset_ = 0.0f;
    float contentHeight_ = -1.0f;
    bool composeOnScroll_ = false;
    bool widthDependent_ = false;
    bool reserveScrollbar_ = false;
    float gap_ = 0.0f;
    float step_ = 0.0f;
    float scrollbarWidth_ = -1.0f;
    float scrollbarGap_ = -1.0f;
    float x_ = 0.0f;
    float y_ = 0.0f;
    bool hasX_ = false;
    bool hasY_ = false;
    int zIndex_ = 0;
};

/** @brief 创建按内容测量的滚动视图构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline ScrollViewBuilder scrollView(core::dsl::Ui& ui, const std::string& id) {
    return ScrollViewBuilder(ui, id);
}

} // namespace components
