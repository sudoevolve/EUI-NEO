#pragma once

#include <functional>
#include <utility>

namespace eui {

/** @brief 页面拥有的显式值容器；仅保存值，不自动订阅依赖，控件通过 bind 写回。 */
template <typename T>
class Signal {
public:
    /** @brief 页面拥有的显式值容器；仅保存值，不自动订阅依赖，控件通过 bind 写回。 */
    Signal() = default;
    /** @brief 页面拥有的显式值容器；仅保存值，不自动订阅依赖，控件通过 bind 写回。 */
    explicit Signal(T value) : value_(std::move(value)) {}

    /** @brief 借用 Signal 内部值；可变引用不会自动触发 UI 更新。 */
    const T& get() const { return value_; }
    /** @brief 借用 Signal 内部值；可变引用不会自动触发 UI 更新。 */
    T& get() { return value_; }

    /** @brief 更新 Signal 保存的值；需要通过 bind 或显式请求让界面反映变化。 */
    void set(const T& value) { value_ = value; }
    /** @brief 更新 Signal 保存的值；需要通过 bind 或显式请求让界面反映变化。 */
    void set(T&& value) { value_ = std::move(value); }

    /** @brief 借用当前保存值；可写引用不会自动触发 UI 更新。 */
    const T& value() const { return value_; }
    /** @brief 借用当前保存值；可写引用不会自动触发 UI 更新。 */
    T& value() { return value_; }

    /** @brief 替换当前对象的值或转移资源；返回当前对象引用。 */
    Signal& operator=(const T& value) {
        set(value);
        return *this;
    }

    /** @brief 替换当前对象的值或转移资源；返回当前对象引用。 */
    Signal& operator=(T&& value) {
        set(std::move(value));
        return *this;
    }

private:
    T value_{};
};

/** @brief 用给定初值构造显式 Signal 值容器。 */
template <typename T>
Signal<T> signal(T value) {
    return Signal<T>(std::move(value));
}

namespace detail {

// Keep the write-back independent of the last registered observer.
template <typename... Args>
class BoundCallback {
public:
    using Callback = std::function<void(Args...)>;

    void bind(Callback write) { write_ = std::move(write); }
    void observe(Callback observer) { observer_ = std::move(observer); }
    bool hasObserver() const { return static_cast<bool>(observer_); }
    explicit operator bool() const { return write_ || observer_; }

    Callback callback() const {
        if (!write_) return observer_;
        if (!observer_) return write_;
        return [write = write_, observer = observer_](Args... args) {
            write(args...);
            observer(args...);
        };
    }

private:
    Callback write_;
    Callback observer_;
};

} // namespace detail
} // namespace eui
