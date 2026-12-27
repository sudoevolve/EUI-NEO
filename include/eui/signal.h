#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace eui {

namespace detail {
// A new observer replaces all dependencies of a composition in one operation.
// Only the Runtime owns observers. Signals never retain a page or a callback.
struct SignalObserver {
    bool dirty = false;
    void (*wake)() = nullptr;
};

class SignalReads {
public:
    explicit SignalReads(const std::shared_ptr<SignalObserver>& observer)
        : previous_(std::exchange(current, observer)) {}
    ~SignalReads() { current = std::move(previous_); }
    SignalReads(const SignalReads&) = delete;
    inline static thread_local std::shared_ptr<SignalObserver> current;
private:
    std::shared_ptr<SignalObserver> previous_;
};

template <class T, class = void>
struct SignalEquality : std::false_type {};
template <class T>
struct SignalEquality<T, std::void_t<decltype(bool(std::declval<const T&>() == std::declval<const T&>()))>>
    : std::true_type {};

// C++17 declares vector equality even when comparing the elements would not compile.
template <class T>
struct SignalComparable : SignalEquality<T> {};
template <class T, class Allocator>
struct SignalComparable<std::vector<T, Allocator>> : SignalComparable<T> {};

class SignalReaders {
public:
    SignalReaders() = default;
    SignalReaders(const SignalReaders&) {}
    SignalReaders& operator=(const SignalReaders&) { return *this; }

    void track() const {
        const auto& current = SignalReads::current;
        if (!current) return;
        prune();
        for (const auto& weak : readers_) if (weak.lock() == current) return;
        readers_.push_back(current);
    }
    void notify() const {
        prune();
        for (const auto& weak : readers_) {
            if (auto reader = weak.lock(); reader && !reader->dirty) {
                reader->dirty = true;
                if (reader->wake) reader->wake();
            }
        }
    }
private:
    void prune() const {
        readers_.erase(std::remove_if(readers_.begin(), readers_.end(),
            [](const auto& weak) { return weak.expired(); }), readers_.end());
    }
    mutable std::vector<std::weak_ptr<SignalObserver>> readers_;
};
} // namespace detail

/** @brief 在 UI 线程使用。Runtime 组合期间读取会订阅更新，写入会唤醒相关窗口。 */
template <typename T>
class Signal {
public:
    Signal() = default;
    explicit Signal(T value) : value_(std::move(value)) {}
    Signal(const Signal&) = default;
    Signal(Signal&&) = default;
    Signal& operator=(const Signal& other) { if (this != &other) set(other.value_); return *this; }
    Signal& operator=(Signal&& other) { if (this != &other) set(std::move(other.value_)); return *this; }

    /** @brief 借用 Signal 内部值；可变引用不会自动触发 UI 更新。 */
    const T& get() const { readers_.track(); return value_; }
    /** @brief 借用 Signal 内部值；可变引用不会自动触发 UI 更新。 */
    T& get() { readers_.track(); return value_; }

    void set(const T& value) { assign(value); }
    void set(T&& value) { assign(std::move(value)); }
    /** @brief 原地修改 get() 返回的引用后，手动通知读取者。 */
    void notify() const { readers_.notify(); }
    /** @brief 读取值但不订阅，例如只在事件处理时需要的快照。 */
    const T& peek() const { return value_; }

    /** @brief 借用当前保存值；可写引用不会自动触发 UI 更新。 */
    const T& value() const { return get(); }
    /** @brief 借用当前保存值；可写引用不会自动触发 UI 更新。 */
    T& value() { return get(); }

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
    template<class U>
    void assign(U&& value) {
        if constexpr (detail::SignalComparable<T>::value) {
            if (value_ == value) return;
        }
        value_ = std::forward<U>(value);
        notify();
    }
    T value_{};
    detail::SignalReaders readers_;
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
