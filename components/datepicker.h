#pragma once

#include "components/theme.h"
#include "core/dsl.h"
#include "eui/signal.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>

namespace components {

/** @brief 日期选择器的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct DatePickerStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    DatePickerStyle() : DatePickerStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit DatePickerStyle(const theme::ThemeColorTokens& tokens) {
        backdrop = theme::color(0.0f, 0.0f, 0.0f, tokens.dark ? 0.42f : 0.26f);
        surface = tokens.dark
            ? core::mixColor(tokens.surface, theme::color(0.0f, 0.0f, 0.0f), 0.14f)
            : tokens.surface;
        column = theme::withAlpha(tokens.text, tokens.dark ? 0.045f : 0.035f);
        selected = theme::withAlpha(tokens.primary, tokens.dark ? 0.18f : 0.12f);
        text = tokens.text;
        mutedText = theme::withOpacity(tokens.text, 0.58f);
        accent = tokens.primary;
        border = theme::withOpacity(tokens.border, 0.80f);
        shadow = theme::popupShadow(tokens);
        radius = tokens.metrics.radius.overlay;
    }

    /** @brief 覆盖页面的遮罩色。 */
    core::Color backdrop;
    /** @brief 主内容表面色。 */
    core::Color surface;
    /** @brief 滚轮选择列背景色，RGBA 分量使用 0..1。 */
    core::Color column;
    /** @brief 选中背景色，RGBA 分量使用 0..1。 */
    core::Color selected;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 次要文本颜色。 */
    core::Color mutedText;
    /** @brief 强调色。 */
    core::Color accent;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 圆角逻辑半径。 */
    float radius = 16.0f;
};

/** @brief 日期选择器声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class DatePickerBuilder {
    struct DateDraft;

public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    DatePickerBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~DatePickerBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 设置弹层展开状态；受控用法需保存 onOpenChange 通知的新值。 */
    DatePickerBuilder& open(bool value = true) { open_ = value; return *this; }
    /** @brief 双向绑定弹层开关；Signal 必须在回调期间有效。 */
    DatePickerBuilder& bindOpen(eui::Signal<bool>& signal) {
        open(signal.get());
        onOpenChange_.bind([&signal](bool value) { signal.set(value); });
        return *this;
    }
    /** @brief 提供屏幕逻辑宽高，用于把浮层约束在窗口内。 */
    DatePickerBuilder& screen(float width, float height) { screenWidth_ = width; screenHeight_ = height; return *this; }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    DatePickerBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置日期业务值；月份以 1 开始。 */
    DatePickerBuilder& date(int year, int month, int day) {
        year_ = std::clamp(year, 1900, 2200);
        month_ = std::clamp(month, 1, 12);
        day_ = std::clamp(day, 1, daysInMonth(year_, month_));
        return *this;
    }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    DatePickerBuilder& style(const DatePickerStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    DatePickerBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = DatePickerStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    DatePickerBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 指定绘制与命中层级，不参与尺寸计算。 */
    DatePickerBuilder& zIndex(int value) { zIndex_ = value; return *this; }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    DatePickerBuilder& onChange(std::function<void(int, int, int)> callback) { onChange_ = std::move(callback); return *this; }
    /** @brief 绑定弹层展开或关闭通知；受控用法需同步保存新值。 */
    DatePickerBuilder& onOpenChange(std::function<void(bool)> callback) { onOpenChange_.observe(std::move(callback)); return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const float panelWidth = std::min(width_, std::max(0.0f, screenWidth_ - metrics_.spacing.overlay));
        const float panelHeight = std::min(height_, std::max(0.0f, screenHeight_ - metrics_.spacing.overlay));
        const float panelX = std::max(metrics_.spacing.panel, (screenWidth_ - panelWidth) * 0.5f);
        const float panelY = std::max(metrics_.spacing.panel, (screenHeight_ - panelHeight) * 0.5f);
        const float visible = open_ ? 1.0f : 0.0f;
        const float panelScale = open_ ? 1.0f : 0.965f;
        const float panelOffsetY = open_ ? 0.0f : 14.0f;
        const std::function<void(bool)> onOpenChange = onOpenChange_.callback();
        DateDraft* draft = &ui_.state<DateDraft>(id_ + ".draft");
        syncDraft(*draft, open_, year_, month_, day_);

        ui_.stack(id_)
            .accessible(core::AccessibleRole::Dialog, "Date picker").accessibleHidden(!open_).focusScope(open_)
            .onDismiss([onOpenChange] { if (onOpenChange) onOpenChange(false); })
            .size(screenWidth_, screenHeight_)
            .zIndex(zIndex_)
            .content([&] {
                ui_.rect(id_ + ".backdrop")
                    .tabStop(false).preserveFocusOnPress()
                    .size(screenWidth_, screenHeight_)
                    .states(style_.backdrop, style_.backdrop, style_.backdrop)
                    .opacity(visible)
                    .transition(transition_)
                    .animate(core::AnimProperty::Opacity)
                    .disabled(!open_)
                    .onClick([onOpenChange] {
                        if (onOpenChange) {
                            onOpenChange(false);
                        }
                    })
                    .onScroll([](const core::ScrollEvent&) {})
                    .build();

                ui_.stack(id_ + ".panel")
                    .x(panelX)
                    .y(panelY)
                    .size(panelWidth, panelHeight)
                    .opacity(visible)
                    .translateY(panelOffsetY)
                    .scale(panelScale)
                    .transformOrigin(0.5f, 0.5f)
                    .transition(transition_)
                    .animate(core::AnimProperty::Opacity | core::AnimProperty::Transform)
                    .content([&, draft] {
                        panel(panelWidth, panelHeight, draft);
                    })
                    .build();
            })
            .build();
    }

private:
    struct DragState {
        core::Rect bounds;
        double startY = 0.0;
        int startValue = 0;
    };

    struct DateDraft {
        bool active = false;
        int year = 2026;
        int month = 1;
        int day = 1;
    };

    struct WheelItemVisual {
        float opacity = 1.0f;
        float translateY = 0.0f;
        float scaleX = 1.0f;
        float scaleY = 1.0f;
    };

    static bool leapYear(int year) {
        return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    }

    static int daysInMonth(int year, int month) {
        static constexpr std::array<int, 12> days{{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}};
        month = std::clamp(month, 1, 12);
        if (month == 2 && leapYear(year)) {
            return 29;
        }
        return days[static_cast<std::size_t>(month - 1)];
    }

    static void syncDraft(DateDraft& draft, bool open, int year, int month, int day) {
        if (!open || !draft.active) {
            draft.year = std::clamp(year, 1900, 2200);
            draft.month = std::clamp(month, 1, 12);
            draft.day = std::clamp(day, 1, daysInMonth(draft.year, draft.month));
            draft.active = open;
        }
    }

    static int wrapValue(int value, int minValue, int maxValue) {
        const int span = maxValue - minValue + 1;
        if (span <= 0) {
            return minValue;
        }
        int shifted = (value - minValue) % span;
        if (shifted < 0) {
            shifted += span;
        }
        return minValue + shifted;
    }

    static std::string formatDate(int year, int month, int day) {
        char buffer[16] = {};
        std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", year, month, day);
        return std::string(buffer);
    }

    static const char* monthName(int month) {
        static constexpr std::array<const char*, 12> names{{
            "January", "February", "March", "April", "May", "June",
            "July", "August", "September", "October", "November", "December"
        }};
        return names[static_cast<std::size_t>(std::clamp(month, 1, 12) - 1)];
    }

    static int columnValue(int column, int year, int month, int day) {
        if (column == 0) {
            return month;
        }
        if (column == 1) {
            return day;
        }
        return year;
    }

    static std::string itemText(int column, int value, int offset, int year, int month) {
        if (column == 0) {
            return monthName(wrapValue(value + offset, 1, 12));
        }
        if (column == 1) {
            return std::to_string(wrapValue(value + offset, 1, daysInMonth(year, month)));
        }
        const int nextYear = value + offset;
        if (nextYear < 1900 || nextYear > 2200) {
            return std::string{};
        }
        return std::to_string(nextYear);
    }

    static void applyColumnValue(int column, int value, DateDraft* draft) {
        if (draft == nullptr) {
            return;
        }

        int nextYear = std::clamp(draft->year, 1900, 2200);
        int nextMonth = std::clamp(draft->month, 1, 12);
        int nextDay = std::clamp(draft->day, 1, daysInMonth(nextYear, nextMonth));
        if (column == 0) {
            nextMonth = wrapValue(value, 1, 12);
            nextDay = std::min(nextDay, daysInMonth(nextYear, nextMonth));
        } else if (column == 1) {
            nextDay = wrapValue(value, 1, daysInMonth(nextYear, nextMonth));
        } else {
            nextYear = std::clamp(value, 1900, 2200);
            nextDay = std::min(nextDay, daysInMonth(nextYear, nextMonth));
        }

        draft->year = nextYear;
        draft->month = nextMonth;
        draft->day = nextDay;
    }

    static int rowOffsetFromPointer(double pointerY, const core::Rect& bounds, float columnHeight, float rowHeight) {
        const float scale = columnHeight > 0.0f ? bounds.height / columnHeight : 1.0f;
        const float localY = static_cast<float>((pointerY - bounds.y) / std::max(0.001f, scale));
        return std::clamp(static_cast<int>(std::round((localY - columnHeight * 0.5f) / rowHeight)), -3, 3);
    }

    static WheelItemVisual wheelItemVisual(int offset, bool hidden) {
        if (hidden) {
            return {0.0f, 0.0f, 1.0f, 1.0f};
        }
        const int distance = offset < 0 ? -offset : offset;
        const float distanceAmount = static_cast<float>(distance);
        const float direction = offset < 0 ? -1.0f : (offset > 0 ? 1.0f : 0.0f);
        return {
            std::clamp(1.0f - distanceAmount * 0.25f, 0.48f, 1.0f),
            -direction * distanceAmount * distanceAmount * 2.4f,
            std::clamp(1.0f - distanceAmount * 0.015f, 0.95f, 1.0f),
            std::clamp(1.0f - distanceAmount * 0.120f, 0.72f, 1.0f)
        };
    }

    void panel(float width, float height, DateDraft* draft) {
        const float titleHeight = metrics_.control.compact * 2.0f + metrics_.spacing.micro;
        const float bottomPad = metrics_.spacing.panel;
        const float rowHeight = metrics_.control.segmented + metrics_.spacing.micro;
        const float columnY = titleHeight + metrics_.spacing.compact;
        const float columnHeight = std::max(metrics_.control.navigation * 3.0f,
                                            height - titleHeight - bottomPad - metrics_.spacing.compact);
        const float gap = metrics_.spacing.content;
        const float pad = metrics_.spacing.panel;
        const float monthWidth = std::max(118.0f, (width - pad * 2.0f - gap * 2.0f) * 0.44f);
        const float dayWidth = std::max(68.0f, (width - pad * 2.0f - gap * 2.0f) * 0.22f);
        const float yearWidth = std::max(86.0f, width - pad * 2.0f - gap * 2.0f - monthWidth - dayWidth);
        const std::function<void(bool)> onOpenChange = onOpenChange_.callback();
        const std::function<void(int, int, int)> onChange = onChange_;
        const int committedYear = year_;
        const int committedMonth = month_;
        const int committedDay = day_;

        ui_.rect(id_ + ".panel.bg")
            .size(width, height)
            .color(style_.surface)
            .radius(style_.radius)
            .border(metrics_.spacing.hairline, style_.border)
            .shadow(style_.shadow)
            .build();

        ui_.rect(id_ + ".panel.hit")
            .size(width, height)
            .states(theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                    theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                    theme::color(0.0f, 0.0f, 0.0f, 0.0f))
            .disabled(!open_)
            .blockPointer()
            .onScroll([](const core::ScrollEvent&) {})
            .build();

        ui_.text(id_ + ".title")
            .x(24.0f)
            .y(metrics_.typography.control)
            .size(std::max(0.0f, width - metrics_.spacing.overlay * 2.0f - metrics_.control.compact),
                  metrics_.spacing.header)
            .text("Date")
            .fontSize(metrics_.typography.heading)
            .lineHeight(metrics_.typography.heading + metrics_.typography.lineGapRelaxed)
            .color(style_.text)
            .build();

        ui_.rect(id_ + ".done.bg")
            .accessible(core::AccessibleRole::Button, "Confirm date")
            .x(std::max(0.0f, width - metrics_.spacing.overlay - metrics_.control.segmented))
            .y(metrics_.typography.control)
            .size(metrics_.spacing.overlay + metrics_.spacing.content, metrics_.spacing.header)
            .states(style_.accent,
                    core::mixColor(style_.accent, theme::color(1.0f, 1.0f, 1.0f), 0.12f),
                    core::mixColor(style_.accent, theme::color(0.0f, 0.0f, 0.0f), 0.14f))
            .radius(metrics_.spacing.header * 0.5f)
            .disabled(!open_)
            .onClick([draft, committedYear, committedMonth, committedDay, onChange, onOpenChange] {
                if (draft != nullptr && onChange &&
                    (draft->year != committedYear || draft->month != committedMonth || draft->day != committedDay)) {
                    onChange(draft->year, draft->month, draft->day);
                }
                if (onOpenChange) {
                    onOpenChange(false);
                }
            })
            .build();

        ui_.text(id_ + ".done.text")
            .x(std::max(0.0f, width - metrics_.spacing.overlay - metrics_.control.segmented))
            .y(metrics_.typography.control)
            .size(metrics_.spacing.overlay + metrics_.spacing.content, metrics_.spacing.header)
            .text("Done")
            .fontSize(metrics_.typography.option)
            .lineHeight(metrics_.typography.option + metrics_.typography.lineGapTight)
            .color(theme::color(1.0f, 1.0f, 1.0f))
            .horizontalAlign(core::HorizontalAlign::Center)
            .verticalAlign(core::VerticalAlign::Center)
            .build();

        wheelColumn(0, pad, columnY, monthWidth, columnHeight, rowHeight, draft);
        wheelColumn(1, pad + monthWidth + gap, columnY, dayWidth, columnHeight, rowHeight, draft);
        wheelColumn(2, pad + monthWidth + gap + dayWidth + gap, columnY, yearWidth, columnHeight, rowHeight, draft);
    }

    void wheelColumn(int column, float x, float y, float width, float height, float rowHeight, DateDraft* draft) {
        const std::string columnId = id_ + ".column." + std::to_string(column);
        DragState* state = &ui_.state<DragState>(columnId + ".drag");
        const int year = draft != nullptr ? draft->year : year_;
        const int month = draft != nullptr ? draft->month : month_;
        const int day = draft != nullptr ? draft->day : day_;
        const int value = columnValue(column, year, month, day);

        ui_.rect(columnId + ".bg")
            .x(x)
            .y(y)
            .size(width, height)
            .color(style_.column)
            .radius(style_.radius)
            .build();

        ui_.rect(columnId + ".selected")
            .x(x + 7.0f)
            .y(y + height * 0.5f - rowHeight * 0.5f)
            .size(std::max(0.0f, width - metrics_.spacing.content - metrics_.spacing.micro), rowHeight)
            .color(style_.selected)
            .radius(metrics_.radius.popup + metrics_.spacing.hairline)
            .build();

        ui_.rect(columnId + ".hit")
            .accessible(core::AccessibleRole::Slider, column == 0 ? "Month" : (column == 1 ? "Day" : "Year"), std::to_string(value))
            .onKeyEvent([draft, column](const core::KeyEvent& event) {
                if (!event.isDown() || !draft) return false;
                int delta = 0;
                if (event.key == core::InputKey::Up || event.key == core::InputKey::Left) delta = -1;
                else if (event.key == core::InputKey::Down || event.key == core::InputKey::Right) delta = 1;
                else if (event.key == core::InputKey::PageUp) delta = -10;
                else if (event.key == core::InputKey::PageDown) delta = 10;
                else return false;
                applyColumnValue(column, columnValue(column, draft->year, draft->month, draft->day) + delta, draft);
                return true;
            })
            .x(x)
            .y(y)
            .size(width, height)
            .states(theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                    theme::color(0.0f, 0.0f, 0.0f, 0.0f),
                    theme::color(0.0f, 0.0f, 0.0f, 0.0f))
            .disabled(!open_)
            .onPress([state, draft, column, height, rowHeight, value](const core::PointerEvent& event, const core::Rect& bounds) {
                state->bounds = bounds;
                state->startY = event.y;
                state->startValue = value;
                applyColumnValue(column, value + rowOffsetFromPointer(event.y, bounds, height, rowHeight), draft);
            })
            .onDrag([state, draft, column, height, rowHeight](const core::dsl::DragEvent& event) {
                const float scale = height > 0.0f ? state->bounds.height / height : 1.0f;
                const int delta = static_cast<int>(std::round((state->startY - event.y) / std::max(0.001f, scale) / rowHeight));
                applyColumnValue(column, state->startValue + delta, draft);
            })
            .onScroll([draft, column, value](const core::ScrollEvent& event) {
                if (std::fabs(event.y) > 0.001) {
                    const int currentValue = draft != nullptr ? columnValue(column, draft->year, draft->month, draft->day) : value;
                    applyColumnValue(column, currentValue + (event.y > 0.0 ? -1 : 1), draft);
                }
            })
            .build();

        for (int offset = -2; offset <= 2; ++offset) {
            const std::string text = itemText(column, value, offset, year, month);
            const bool active = offset == 0;
            const int distance = offset < 0 ? -offset : offset;
            const WheelItemVisual visual = wheelItemVisual(offset, text.empty());
            ui_.text(columnId + ".item." + std::to_string(offset + 2))
                .x(x + 4.0f)
                .y(y + height * 0.5f - rowHeight * 0.5f + static_cast<float>(offset) * rowHeight)
                .size(std::max(0.0f, width - 8.0f), rowHeight)
                .zIndex(10 - distance)
                .text(text)
                .fontSize(active ? metrics_.typography.title : metrics_.typography.option)
                .lineHeight(active
                    ? metrics_.typography.title + metrics_.typography.lineGap
                    : metrics_.typography.option + metrics_.typography.lineGap)
                .color(active ? style_.text : style_.mutedText)
                .opacity(visual.opacity)
                .translateY(visual.translateY)
                .scale(visual.scaleX, visual.scaleY)
                .transformOrigin(0.5f, 0.5f)
                .horizontalAlign(core::HorizontalAlign::Center)
                .verticalAlign(core::VerticalAlign::Center)
                .transition(transition_)
                .animate(core::AnimProperty::TextColor | core::AnimProperty::Opacity | core::AnimProperty::Transform)
                .build();
        }
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    DatePickerStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    std::function<void(int, int, int)> onChange_;
    eui::detail::BoundCallback<bool> onOpenChange_;
    int year_ = 2026;
    int month_ = 4;
    int day_ = 28;
    float screenWidth_ = 800.0f;
    float screenHeight_ = 600.0f;
    float width_ = 420.0f;
    float height_ = 270.0f;
    bool open_ = false;
    int zIndex_ = 1000;
};

/** @brief 创建日期选择器构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline DatePickerBuilder datePicker(core::dsl::Ui& ui, const std::string& id) {
    return DatePickerBuilder(ui, id);
}

} // namespace components
