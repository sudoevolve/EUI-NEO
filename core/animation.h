#pragma once

#include "core/layout.h"
#include "core/render/render_types.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace core {

/** @brief 归一化时间的缓动曲线。 */
enum class Ease {
    Linear /**< 线性映射或线性插值。 */,
    InQuad /**< 二次方缓入。 */,
    OutQuad /**< 二次方缓出。 */,
    InOutQuad /**< 二次方缓入缓出。 */,
    OutCubic /**< 三次方缓出。 */,
    InOutCubic /**< 三次方缓入缓出。 */,
    OutExpo /**< 指数缓出。 */,
    OutBack /**< 带轻微越界回弹的缓出。 */
};

/** @brief 可组合的过渡属性位标志。 */
enum class AnimProperty : std::uint32_t {
    None /**< 不对任何属性执行过渡。 */ = 0,
    Frame /**< 布局矩形过渡。 */ = 1u << 0,
    Color /**< 图元颜色过渡。 */ = 1u << 1,
    TextColor /**< 文字色过渡。 */ = 1u << 2,
    Opacity /**< 透明度过渡。 */ = 1u << 3,
    Radius /**< 圆角半径过渡。 */ = 1u << 4,
    Border /**< 边框过渡。 */ = 1u << 5,
    Shadow /**< 阴影过渡。 */ = 1u << 6,
    Blur /**< 模糊过渡。 */ = 1u << 7,
    Transform /**< 视觉变换过渡。 */ = 1u << 8,
    All /**< 包含全部支持的属性。 */ = 0xFFFFFFFFu
};

/** @brief 合并位标志集合，不改变输入。 */
inline AnimProperty operator|(AnimProperty left, AnimProperty right) {
    return static_cast<AnimProperty>(static_cast<std::uint32_t>(left) | static_cast<std::uint32_t>(right));
}

/** @brief 求位标志集合的交集。 */
inline AnimProperty operator&(AnimProperty left, AnimProperty right) {
    return static_cast<AnimProperty>(static_cast<std::uint32_t>(left) & static_cast<std::uint32_t>(right));
}

/** @brief 把右侧位标志合并到当前集合并返回自身引用。 */
inline AnimProperty& operator|=(AnimProperty& left, AnimProperty right) {
    left = left | right;
    return left;
}

/** @brief 查询属性位集合中是否包含指定动画属性。 */
inline bool hasAnimProperty(AnimProperty mask, AnimProperty property) {
    return (static_cast<std::uint32_t>(mask & property) != 0u);
}

/** @brief 属性过渡配置；持续时间与延迟使用秒，可通过属性位集合限制动画。 */
struct Transition {
    /** @brief 是否启用当前效果。 */
    bool enabled = false;
    /** @brief 过渡持续时间，单位为秒。 */
    float durationSeconds = 0.18f;
    /** @brief 过渡延迟，单位为秒。 */
    float delaySeconds = 0.0f;
    /** @brief 缓动曲线类型。 */
    Ease ease = Ease::OutCubic;
    /** @brief 参与过渡的属性位集合。 */
    AnimProperty properties = AnimProperty::All;

    /** @brief 构造禁用过渡的默认配置。 */
    static Transition none() {
        return {};
    }

    /** @brief 构造指定秒数和缓动曲线的启用过渡。 */
    static Transition make(float duration, Ease easing = Ease::OutCubic) {
        Transition transition;
        transition.enabled = true;
        transition.durationSeconds = std::max(0.0f, duration);
        transition.ease = easing;
        return transition;
    }

    /** @brief 设置持续时间，单位为秒。 */
    Transition& duration(float value) {
        enabled = true;
        durationSeconds = std::max(0.0f, value);
        return *this;
    }

    /** @brief 设置过渡开始前的等待时间，单位为秒。 */
    Transition& delay(float value) {
        enabled = true;
        delaySeconds = std::max(0.0f, value);
        return *this;
    }

    /** @brief 选择过渡时间插值曲线。 */
    Transition& easing(Ease value) {
        enabled = true;
        ease = value;
        return *this;
    }

    /** @brief 选择参与过渡的属性位集合。 */
    Transition& animate(AnimProperty value) {
        enabled = true;
        properties = value;
        return *this;
    }
};

/** @brief 取得全局过渡倍率的内部存储引用。 */
inline float& transitionDurationScaleStorage() {
    static float value = 1.0f;
    return value;
}

/** @brief 设置全局过渡时间倍率，钳制在 0.05..8。 */
inline void setGlobalTransitionDurationScale(float value) {
    transitionDurationScaleStorage() = std::clamp(value, 0.05f, 8.0f);
}

/** @brief 读取当前全局过渡时间倍率。 */
inline float globalTransitionDurationScale() {
    return transitionDurationScaleStorage();
}

/** @brief 返回应用全局时间倍率后的过渡副本。 */
inline Transition scaledTransition(Transition transition) {
    const float scale = globalTransitionDurationScale();
    transition.durationSeconds *= scale;
    transition.delaySeconds *= scale;
    return transition;
}

/** @brief 把归一化进度映射为指定缓动曲线的进度。 */
inline float applyEase(Ease ease, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    switch (ease) {
    case Ease::Linear:
        return t;
    case Ease::InQuad:
        return t * t;
    case Ease::OutQuad:
        return 1.0f - (1.0f - t) * (1.0f - t);
    case Ease::InOutQuad:
        return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) * 0.5f;
    case Ease::OutCubic:
        return 1.0f - std::pow(1.0f - t, 3.0f);
    case Ease::InOutCubic:
        return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
    case Ease::OutExpo:
        return t >= 1.0f ? 1.0f : 1.0f - std::pow(2.0f, -14.0f * t);
    case Ease::OutBack: {
        constexpr float c1 = 1.70158f;
        constexpr float c3 = c1 + 1.0f;
        return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
    }
    }
    return t;
}

/** @brief 按容差判断动画值是否可视为相同。 */
inline bool closeEnough(float left, float right, float epsilon = 0.001f) {
    return std::fabs(left - right) <= epsilon;
}

/** @brief 按容差判断动画值是否可视为相同。 */
inline bool closeEnough(const Vec2& left, const Vec2& right, float epsilon = 0.001f) {
    return closeEnough(left.x, right.x, epsilon) && closeEnough(left.y, right.y, epsilon);
}

/** @brief 按容差判断动画值是否可视为相同。 */
inline bool closeEnough(const Color& left, const Color& right, float epsilon = 0.001f) {
    return closeEnough(left.r, right.r, epsilon) &&
           closeEnough(left.g, right.g, epsilon) &&
           closeEnough(left.b, right.b, epsilon) &&
           closeEnough(left.a, right.a, epsilon);
}

/** @brief 按容差判断动画值是否可视为相同。 */
inline bool closeEnough(const Rect& left, const Rect& right, float epsilon = 0.001f) {
    return closeEnough(left.x, right.x, epsilon) &&
           closeEnough(left.y, right.y, epsilon) &&
           closeEnough(left.width, right.width, epsilon) &&
           closeEnough(left.height, right.height, epsilon);
}

/** @brief 按容差判断动画值是否可视为相同。 */
inline bool closeEnough(const LayoutRect& left, const LayoutRect& right, float epsilon = 0.001f) {
    return closeEnough(left.x, right.x, epsilon) &&
           closeEnough(left.y, right.y, epsilon) &&
           closeEnough(left.width, right.width, epsilon) &&
           closeEnough(left.height, right.height, epsilon);
}

/** @brief 按容差判断动画值是否可视为相同。 */
inline bool closeEnough(const Border& left, const Border& right, float epsilon = 0.001f) {
    return closeEnough(left.width, right.width, epsilon) && closeEnough(left.color, right.color, epsilon);
}

/** @brief 按容差判断动画值是否可视为相同。 */
inline bool closeEnough(const Shadow& left, const Shadow& right, float epsilon = 0.001f) {
    return left.enabled == right.enabled &&
           closeEnough(left.offset, right.offset, epsilon) &&
           closeEnough(left.blur, right.blur, epsilon) &&
           closeEnough(left.spread, right.spread, epsilon) &&
           closeEnough(left.color, right.color, epsilon) &&
           left.inset == right.inset;
}

/** @brief 按容差判断动画值是否可视为相同。 */
inline bool closeEnough(const Transform& left, const Transform& right, float epsilon = 0.001f) {
    return closeEnough(left.translate, right.translate, epsilon) &&
           closeEnough(left.translateZ, right.translateZ, epsilon) &&
           closeEnough(left.scale, right.scale, epsilon) &&
           closeEnough(left.rotate, right.rotate, epsilon) &&
           closeEnough(left.rotateX, right.rotateX, epsilon) &&
           closeEnough(left.rotateY, right.rotateY, epsilon) &&
           closeEnough(left.origin, right.origin, epsilon) &&
           closeEnough(left.perspective, right.perspective, epsilon);
}

/** @brief 按平滑目标容差判断是否需要继续更新。 */
inline bool closeEnoughSmoothTarget(float left, float right) {
    return closeEnough(left, right, 0.012f);
}

/** @brief 按平滑目标容差判断是否需要继续更新。 */
template <typename T>
inline bool closeEnoughSmoothTarget(const T& left, const T& right) {
    return closeEnough(left, right);
}

/** @brief 对框架支持的类型执行线性插值。 */
inline float lerpValue(float from, float to, float amount) {
    return from + (to - from) * amount;
}

/** @brief 对框架支持的类型执行线性插值。 */
inline Vec2 lerpValue(const Vec2& from, const Vec2& to, float amount) {
    return {lerpValue(from.x, to.x, amount), lerpValue(from.y, to.y, amount)};
}

/** @brief 对框架支持的类型执行线性插值。 */
inline Color lerpValue(const Color& from, const Color& to, float amount) {
    return mixColor(from, to, amount);
}

/** @brief 对框架支持的类型执行线性插值。 */
inline Rect lerpValue(const Rect& from, const Rect& to, float amount) {
    return {
        lerpValue(from.x, to.x, amount),
        lerpValue(from.y, to.y, amount),
        lerpValue(from.width, to.width, amount),
        lerpValue(from.height, to.height, amount)
    };
}

/** @brief 对框架支持的类型执行线性插值。 */
inline LayoutRect lerpValue(const LayoutRect& from, const LayoutRect& to, float amount) {
    return {
        lerpValue(from.x, to.x, amount),
        lerpValue(from.y, to.y, amount),
        lerpValue(from.width, to.width, amount),
        lerpValue(from.height, to.height, amount)
    };
}

/** @brief 对框架支持的类型执行线性插值。 */
inline Border lerpValue(const Border& from, const Border& to, float amount) {
    return {lerpValue(from.width, to.width, amount), lerpValue(from.color, to.color, amount)};
}

/** @brief 对框架支持的类型执行线性插值。 */
inline Shadow lerpValue(Shadow from, Shadow to, float amount) {
    if (!from.enabled) {
        from.color.a = 0.0f;
    }
    if (!to.enabled) {
        to.color.a = 0.0f;
    }

    return {
        from.enabled || to.enabled,
        lerpValue(from.offset, to.offset, amount),
        lerpValue(from.blur, to.blur, amount),
        lerpValue(from.spread, to.spread, amount),
        lerpValue(from.color, to.color, amount),
        amount < 0.5f ? from.inset : to.inset
    };
}

/** @brief 对框架支持的类型执行线性插值。 */
inline Transform lerpValue(const Transform& from, const Transform& to, float amount) {
    return {
        lerpValue(from.translate, to.translate, amount),
        lerpValue(from.translateZ, to.translateZ, amount),
        lerpValue(from.scale, to.scale, amount),
        lerpValue(from.rotate, to.rotate, amount),
        lerpValue(from.rotateX, to.rotateX, amount),
        lerpValue(from.rotateY, to.rotateY, amount),
        lerpValue(from.origin, to.origin, amount),
        lerpValue(from.perspective, to.perspective, amount)
    };
}

/** @brief 保留当前值与目标值的过渡状态；T 需支持框架已有的插值操作。 */
template <typename T>
class AnimatedValue {
public:
    /** @brief 更新目标值与过渡设置；返回是否改变目标。 */
    bool setTarget(const T& target, const Transition& transition, bool animateProperty = true) {
        if (!initialized_) {
            initialized_ = true;
            start_ = target;
            current_ = target;
            target_ = target;
            active_ = false;
            return true;
        }

        if (closeEnough(target_, target)) {
            return false;
        }

        target_ = target;
        if (!transition.enabled || !animateProperty || transition.durationSeconds <= 0.0f) {
            start_ = target;
            current_ = target;
            active_ = false;
            elapsedSeconds_ = 0.0f;
            return true;
        }

        start_ = current_;
        // The property mask and enabled flag are consumed above. Store only
        // the timing information used by tick(), at the original precision.
        const auto timing = scaledTransition(transition);
        durationSeconds_ = timing.durationSeconds;
        delaySeconds_ = timing.delaySeconds;
        ease_ = timing.ease;
        elapsedSeconds_ = 0.0f;
        active_ = true;
        return true;
    }

    /** @brief 按本帧秒数推进动画状态，返回当前值是否变化。 */
    bool tick(float deltaSeconds) {
        if (!active_) {
            return false;
        }

        const T previous = current_;
        elapsedSeconds_ += std::max(0.0f, deltaSeconds);
        const float localTime = elapsedSeconds_ - delaySeconds_;
        if (localTime <= 0.0f) {
            return false;
        }

        const float duration = std::max(0.0001f, durationSeconds_);
        const float amount = applyEase(ease_, localTime / duration);
        current_ = lerpValue(start_, target_, amount);

        if (localTime >= duration || closeEnough(current_, target_)) {
            current_ = target_;
            active_ = false;
        }

        return !closeEnough(previous, current_);
    }

    /** @brief 借用动画当前值，与目标值可能不同。 */
    const T& value() const {
        return current_;
    }

    /** @brief 查询动画是否仍在推进。 */
    bool isActive() const {
        return active_;
    }

private:
    bool initialized_ = false;
    bool active_ = false;
    float elapsedSeconds_ = 0.0f;
    float durationSeconds_ = 0.0f;
    float delaySeconds_ = 0.0f;
    Ease ease_ = Ease::OutCubic;
    T start_{};
    T current_{};
    T target_{};
};

/** @brief 连续目标的平滑跟随状态，适合 hover 或 pointer 等频繁变化值。 */
template <typename T>
class SmoothedValue {
public:
    /** @brief 按 speed 与本帧秒数指数跟随目标；非正时间或速度立即到达目标，返回值是否变化。 */
    bool update(const T& target, float speed, float deltaSeconds) {
        if (!initialized_) {
            initialized_ = true;
            current_ = target;
            return true;
        }

        const T previous = current_;
        if (closeEnoughSmoothTarget(current_, target)) {
            current_ = target;
            return !closeEnough(previous, current_);
        }

        if (deltaSeconds <= 0.0f || speed <= 0.0f) {
            current_ = target;
        } else {
            const float amount = 1.0f - std::exp(-std::min(speed, 32.0f) * deltaSeconds);
            current_ = lerpValue(current_, target, amount);
        }

        if (closeEnoughSmoothTarget(current_, target)) {
            current_ = target;
        }

        return !closeEnough(previous, current_);
    }

    /** @brief 借用平滑跟随的当前值。 */
    const T& value() const {
        return current_;
    }

    /** @brief 查询平滑状态是否正在移向指定目标。 */
    bool isMovingTo(const T& target) const {
        return !closeEnoughSmoothTarget(current_, target);
    }

private:
    bool initialized_ = false;
    T current_{};
};

} // namespace core
