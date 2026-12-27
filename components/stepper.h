#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "core/dsl.h"
#include "eui/signal.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <string>
#include <utility>

namespace components {

/** @brief 数值步进器的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct StepperStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    StepperStyle() : StepperStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit StepperStyle(const theme::ThemeColorTokens& tokens) {
        button = tokens.surface;
        buttonHover = tokens.surfaceHover;
        buttonPressed = tokens.surfaceActive;
        buttonDisabled = core::mixColor(tokens.surface, tokens.background, tokens.dark ? 0.34f : 0.22f);
        field = core::mixColor(tokens.surface, tokens.background, tokens.dark ? 0.12f : 0.04f);
        fieldBorder = theme::withOpacity(tokens.border, 0.82f);
        text = tokens.text;
        mutedText = theme::withOpacity(tokens.text, 0.42f);
        accent = tokens.primary;
        shadow = theme::buttonShadow(tokens);
        radius = tokens.metrics.radius.card;
    }

    /** @brief 按钮背景色，RGBA 分量使用 0..1。 */
    core::Color button;
    /** @brief 按钮悬停色。 */
    core::Color buttonHover;
    /** @brief 按钮按下色。 */
    core::Color buttonPressed;
    /** @brief 按钮禁用色。 */
    core::Color buttonDisabled;
    /** @brief 字段背景色。 */
    core::Color field;
    /** @brief 字段边框色。 */
    core::Color fieldBorder;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 次要文本颜色。 */
    core::Color mutedText;
    /** @brief 强调色。 */
    core::Color accent;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 圆角逻辑半径。 */
    float radius = 12.0f;
};

/** @brief 数值步进器声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class StepperBuilder : public ComponentLayout<StepperBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    StepperBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~StepperBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    StepperBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置整数业务值，构建时按最小值、最大值和位宽约束。 */
    StepperBuilder& value(long long value) { value_ = value; return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    StepperBuilder& bind(eui::Signal<long long>& signal) {
        value(signal.get());
        onChange_.bind([&signal](long long value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置数值变化的步长。 */
    StepperBuilder& step(long long value) { step_ = value; return *this; }
    /** @brief 设置数值下界。 */
    StepperBuilder& min(long long value) { min_ = value; hasMin_ = true; return *this; }
    /** @brief 设置数值上界。 */
    StepperBuilder& max(long long value) { max_ = value; hasMax_ = true; return *this; }
    /** @brief 选择数值步进器显示进制。 */
    StepperBuilder& base(int value) { base_ = value; return *this; }
    /** @brief 设置数值显示的最少位数。 */
    StepperBuilder& digits(int value) { digits_ = std::max(0, value); return *this; }
    /** @brief 指定二进制或十六进制表示所使用的位宽。 */
    StepperBuilder& bitWidth(int value) { bitWidth_ = std::max(0, value); return *this; }
    /** @brief 控制非十进制数值是否显示进制前缀。 */
    StepperBuilder& showBasePrefix(bool value = true) { showBasePrefix_ = value; return *this; }
    /** @brief 设置步进器数值前缀，不改变业务值。 */
    StepperBuilder& prefix(std::string value) { prefix_ = std::move(value); return *this; }
    /** @brief 控制字符或数值字母是否使用大写。 */
    StepperBuilder& uppercase(bool value = true) { uppercase_ = value; return *this; }
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    StepperBuilder& fontSize(float value) { fontSize_ = std::max(1.0f, value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    StepperBuilder& style(const StepperStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    StepperBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = StepperStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    StepperBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    StepperBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    StepperBuilder& onChange(std::function<void(long long)> callback) { onChange_.observe(std::move(callback)); return *this; }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const int base = clampBase(base_);
        const int bitWidth = std::max(0, bitWidth_);
        const long long minValue = resolvedMin(bitWidth);
        const long long maxValue = resolvedMax(bitWidth);
        const long long currentValue = std::clamp(value_, minValue, maxValue);
        const long long stepValue = std::max(1LL, step_);
        const long long previousValue = decrementValue(currentValue, stepValue, minValue);
        const long long nextValue = incrementValue(currentValue, stepValue, maxValue);
        const bool canDecrease = previousValue != currentValue;
        const bool canIncrease = nextValue != currentValue;
        const float fontSize = fontSize_ > 0.0f ? fontSize_ : metrics_.typography.body;
        const float buttonWidth = std::max(metrics_.control.compact, height_);
        const float gap = metrics_.spacing.compact;
        const float displayWidth = std::max(36.0f, width_ - buttonWidth * 2.0f - gap * 2.0f);
        const float displayX = buttonWidth + gap;
        const float valueFontSize = std::min(fontSize, height_ * 0.48f);
        const float controlFontSize = std::max(metrics_.typography.hint, height_ * 0.42f);
        const std::string valueText = formatValue(currentValue, base, effectiveDigits(base, bitWidth));
        const std::function<void(long long)> onChange = onChange_.callback();

        layoutRoot(ui_.stack(id_))
            .size(width_, height_)
            .content([&] {
                ui_.rect(id_ + ".minus.bg")
                    .accessible(core::AccessibleRole::Button, "Decrease", valueText)
                    .size(buttonWidth, height_)
                    .states(canDecrease ? style_.button : style_.buttonDisabled,
                            canDecrease ? style_.buttonHover : style_.buttonDisabled,
                            canDecrease ? style_.buttonPressed : style_.buttonDisabled)
                    .radius(style_.radius)
                    .border(1.0f, style_.fieldBorder)
                    .shadow(canDecrease ? style_.shadow : core::Shadow{})
                    .transition(transition_)
                    .animate(core::AnimProperty::Color | core::AnimProperty::Border | core::AnimProperty::Shadow)
                    .disabled(!canDecrease)
                    .onClick([onChange, previousValue] {
                        if (onChange) {
                            onChange(previousValue);
                        }
                    })
                    .build();

                ui_.text(id_ + ".minus.text")
                    .size(buttonWidth, height_)
                    .text("-")
                    .fontSize(controlFontSize)
                    .lineHeight(controlFontSize)
                    .color(canDecrease ? style_.text : style_.mutedText)
                    .horizontalAlign(core::HorizontalAlign::Center)
                    .verticalAlign(core::VerticalAlign::Center)
                    .transition(transition_)
                    .animate(core::AnimProperty::TextColor)
                    .build();

                ui_.rect(id_ + ".value.bg")
                    .x(displayX)
                    .size(displayWidth, height_)
                    .color(style_.field)
                    .radius(style_.radius)
                    .border(1.0f, style_.fieldBorder)
                    .transition(transition_)
                    .animate(core::AnimProperty::Color | core::AnimProperty::Border)
                    .build();

                ui_.text(id_ + ".value.text")
                    .x(displayX + metrics_.spacing.control)
                    .size(std::max(0.0f, displayWidth - metrics_.spacing.large), height_)
                    .text(valueText)
                    .fontSize(valueFontSize)
                    .lineHeight(valueFontSize)
                    .color(style_.accent)
                    .horizontalAlign(core::HorizontalAlign::Center)
                    .verticalAlign(core::VerticalAlign::Center)
                    .transition(transition_)
                    .animate(core::AnimProperty::TextColor)
                    .build();

                ui_.rect(id_ + ".plus.bg")
                    .accessible(core::AccessibleRole::Button, "Increase", valueText)
                    .x(displayX + displayWidth + gap)
                    .size(buttonWidth, height_)
                    .states(canIncrease ? style_.button : style_.buttonDisabled,
                            canIncrease ? style_.buttonHover : style_.buttonDisabled,
                            canIncrease ? style_.buttonPressed : style_.buttonDisabled)
                    .radius(style_.radius)
                    .border(1.0f, style_.fieldBorder)
                    .shadow(canIncrease ? style_.shadow : core::Shadow{})
                    .transition(transition_)
                    .animate(core::AnimProperty::Color | core::AnimProperty::Border | core::AnimProperty::Shadow)
                    .disabled(!canIncrease)
                    .onClick([onChange, nextValue] {
                        if (onChange) {
                            onChange(nextValue);
                        }
                    })
                    .build();

                ui_.text(id_ + ".plus.text")
                    .x(displayX + displayWidth + gap)
                    .size(buttonWidth, height_)
                    .text("+")
                    .fontSize(controlFontSize)
                    .lineHeight(controlFontSize)
                    .color(canIncrease ? style_.text : style_.mutedText)
                    .horizontalAlign(core::HorizontalAlign::Center)
                    .verticalAlign(core::VerticalAlign::Center)
                    .transition(transition_)
                    .animate(core::AnimProperty::TextColor)
                    .build();
            })
            .build();
    }

private:
    static int clampBase(int value) {
        return std::clamp(value, 2, 36);
    }

    static unsigned long long magnitudeOf(long long value) {
        if (value >= 0) {
            return static_cast<unsigned long long>(value);
        }
        return static_cast<unsigned long long>(-(value + 1LL)) + 1ULL;
    }

    static std::string formatUnsigned(unsigned long long value, int base, bool uppercase) {
        static constexpr char kDigitsLower[] = "0123456789abcdefghijklmnopqrstuvwxyz";
        static constexpr char kDigitsUpper[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        const char* digits = uppercase ? kDigitsUpper : kDigitsLower;

        if (value == 0ULL) {
            return "0";
        }

        std::string text;
        while (value > 0ULL) {
            const unsigned long long digit = value % static_cast<unsigned long long>(base);
            text.push_back(digits[static_cast<std::size_t>(digit)]);
            value /= static_cast<unsigned long long>(base);
        }
        std::reverse(text.begin(), text.end());
        return text;
    }

    static std::string defaultPrefixForBase(int base, bool uppercase) {
        if (base == 2) {
            return uppercase ? "0B" : "0b";
        }
        if (base == 8) {
            return uppercase ? "0O" : "0o";
        }
        if (base == 16) {
            return uppercase ? "0X" : "0x";
        }
        return {};
    }

    static int digitsFromBitWidth(int base, int bitWidth) {
        if (bitWidth <= 0) {
            return 0;
        }
        const double baseLog = std::log2(static_cast<double>(base));
        if (baseLog <= 0.0) {
            return bitWidth;
        }
        return std::max(1, static_cast<int>(std::ceil(static_cast<double>(bitWidth) / baseLog - 1e-9)));
    }

    static long long incrementValue(long long value, long long step, long long maxValue) {
        if (value >= maxValue) {
            return maxValue;
        }
        if (maxValue < std::numeric_limits<long long>::min() + step) {
            return maxValue;
        }
        if (value > maxValue - step) {
            return maxValue;
        }
        return value + step;
    }

    static long long decrementValue(long long value, long long step, long long minValue) {
        if (value <= minValue) {
            return minValue;
        }
        if (minValue > std::numeric_limits<long long>::max() - step) {
            return minValue;
        }
        if (value < minValue + step) {
            return minValue;
        }
        return value - step;
    }

    long long resolvedMin(int bitWidth) const {
        if (hasMin_) {
            return min_;
        }
        if (bitWidth > 0) {
            return 0;
        }
        return std::numeric_limits<long long>::min();
    }

    long long resolvedMax(int bitWidth) const {
        if (hasMax_) {
            return max_;
        }
        if (bitWidth <= 0) {
            return std::numeric_limits<long long>::max();
        }
        if (bitWidth >= 63) {
            return std::numeric_limits<long long>::max();
        }
        return static_cast<long long>((1ULL << bitWidth) - 1ULL);
    }

    int effectiveDigits(int base, int bitWidth) const {
        if (digits_ > 0) {
            return digits_;
        }
        return digitsFromBitWidth(base, bitWidth);
    }

    std::string formatValue(long long value, int base, int digits) const {
        std::string body = formatUnsigned(magnitudeOf(value), base, uppercase_);
        if (digits > 0 && static_cast<int>(body.size()) < digits) {
            body.insert(body.begin(), static_cast<std::size_t>(digits - static_cast<int>(body.size())), '0');
        }

        const std::string prefixText = prefix_.empty()
            ? (showBasePrefix_ ? defaultPrefixForBase(base, uppercase_) : std::string{})
            : prefix_;

        if (value < 0) {
            return "-" + prefixText + body;
        }
        return prefixText + body;
    }

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    StepperStyle style_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    eui::detail::BoundCallback<long long> onChange_;
    std::string prefix_;
    long long value_ = 0;
    long long step_ = 1;
    long long min_ = 0;
    long long max_ = 0;
    float width_ = 180.0f;
    float height_ = 40.0f;
    float fontSize_ = 0.0f;
    int base_ = 10;
    int digits_ = 0;
    int bitWidth_ = 0;
    bool hasMin_ = false;
    bool hasMax_ = false;
    bool showBasePrefix_ = true;
    bool uppercase_ = true;
};

/** @brief 创建数值步进器构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline StepperBuilder stepper(core::dsl::Ui& ui, const std::string& id) {
    return StepperBuilder(ui, id);
}

} // namespace components
