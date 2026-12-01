#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace modules::plot {

/** Thread-safe latest-display mailbox. Replaces superseded display snapshots, NOT acquisition history.
 * publish/take/close may run concurrently. No callbacks run under the mutex. Does not wake the UI;
 * consume at the application's display cadence (e.g. onTimer at 60 Hz).
 */
template <class T> class LatestValue {
  public:
    /** @brief 线程安全地发布最新显示快照，替换旧快照；关闭后返回 false，不自动唤醒 UI。 */
    bool publish(T value) {
        std::optional<T> next(std::move(value));
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_)
                return false;
            latest_.swap(next);
        }
        return true;
    }
    /** @brief 线程安全地取走最新显示快照；无新值时返回空。 */
    std::optional<T> take() {
        std::optional<T> result;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            result.swap(latest_);
        }
        return result;
    }
    /** @brief 线程安全地关闭信箱并丢弃当前快照；后续 publish 被拒绝。 */
    void close() {
        std::optional<T> previous;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
            previous.swap(latest_);
        }
    }

  private:
    std::mutex mutex_;
    std::optional<T> latest_;
    bool closed_ = false;
};

/** One session per window. Create charts on its UI thread; register shutdownHandler() on that
 * window's onShutdown hook. The handler closes mailboxes, stops producers, then releases all GPU
 * resources before the window/device disappears. No worker may call chart methods directly.
 * Shared chart handles remain CPU objects after shutdown; do not compose them again.
 */
class PlotSession {
    struct State {
        std::thread::id owner = std::this_thread::get_id();
        bool closed = false;
        std::vector<std::function<void()>> releases, closes;
        void check() const {
            if (owner != std::this_thread::get_id())
                throw std::logic_error("plot: session operation requires its UI thread");
        }
        void shutdown(const std::function<void()>& stop) {
            check();
            if (closed)
                return;
            closed = true;
            for (auto& close : closes)
                close();
            closes.clear();
            // The callback must stop/join application-owned workers and must not throw.
            if (stop)
                stop();
            for (auto& release : releases)
                release();
            releases.clear();
        }
    };

  public:
    /** @brief 每窗口绘图会话；在所属 UI 线程创建图表并登记有序退出处理。 */
    PlotSession() : state_(std::make_shared<State>()) {}
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    PlotSession(const PlotSession&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    PlotSession& operator=(const PlotSession&) = delete;
    /** @brief 在所属 UI 线程创建共享图表，并登记窗口退出前的 GPU 释放。 */
    template <class Chart, class... Args> std::shared_ptr<Chart> make(Args&&... args) {
        checkOpen();
        auto chart = std::make_shared<Chart>(std::forward<Args>(args)...);
        state_->releases.push_back([chart] { chart->releaseGpu(); });
        return chart;
    }
    /** @brief 创建由会话管理的最新值信箱；会话关闭时自动关闭。 */
    template <class T> std::shared_ptr<LatestValue<T>> mailbox() {
        checkOpen();
        auto result = std::make_shared<LatestValue<T>>();
        state_->closes.push_back([result] { result->close(); });
        return result;
    }
    /**
     * @brief 生成窗口退出回调：先关闭信箱，再停止生产线程，最后释放 GPU；stopProducers 不得抛异常。
     * @param stopProducers 应用负责停止并 join 生产线程；回调不得抛出异常。
     * @return 注册到所属窗口 onShutdown 的闭包，保持会话状态有效。
     */
    std::function<void()> shutdownHandler(std::function<void()> stopProducers = {}) const {
        checkOpen();
        return [state = state_, stop = std::move(stopProducers)] { state->shutdown(stop); };
    }

  private:
    void checkOpen() const {
        state_->check();
        if (state_->closed)
            throw std::logic_error("plot: session is closed");
    }
    std::shared_ptr<State> state_;
};
} // namespace modules::plot
