#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace core::async {

/** @brief 按稳定 key 保存的异步任务阶段。 */
enum class Status {
    Idle /**< 尚未启动。 */,
    Running /**< 任务正在后台运行。 */,
    Done /**< 任务成功完成。 */,
    Failed /**< 任务失败。 */,
    Canceled /**< 任务已协作取消，不派发旧结果。 */
};

/** @brief 协作取消标记；工作任务需主动检查，取消不会强制终止线程。 */
struct CancelToken {
    /** @brief 共享原子取消标记，供工作任务协作检查。 */
    std::shared_ptr<std::atomic<bool>> flag;

    /** @brief 查询是否收到协作取消标记；没有标记时返回 false。 */
    bool canceled() const {
        return flag && flag->load();
    }
};

/** @brief 异步任务结果，分别携带成功值与错误说明。 */
template <typename T>
struct Result {
    /** @brief 操作是否成功。 */
    bool ok = false;
    /** @brief 业务结果值；含义由所属类型和 ok 状态确定。 */
    T value{};
    /** @brief 操作失败的具体原因。 */
    std::string error;
};

/** @brief 没有业务返回值的异步结果；通过 ok 与 error 区分成功和失败。 */
template <>
struct Result<void> {
    /** @brief 操作是否成功。 */
    bool ok = false;
    /** @brief 操作失败的具体原因。 */
    std::string error;
};

namespace detail {

struct TaskStart {
    bool accepted = false;
    std::uint64_t generation = 0;
    CancelToken token;
};

TaskStart beginTask(const std::string& key, bool restart);
void enqueueWorker(std::function<void()> work);
bool finishTask(const std::string& key, std::uint64_t generation, Status finalStatus, std::function<void()> then);

template <typename T>
struct IsResult : std::false_type {};

template <typename T>
struct IsResult<Result<T>> : std::true_type {};

template <typename T>
struct ResultValue {
    using Type = T;
};

template <typename T>
struct ResultValue<Result<T>> {
    using Type = T;
};

template <>
struct ResultValue<void> {
    using Type = void;
};

template <typename Raw>
using ResultValueType = typename ResultValue<std::decay_t<Raw>>::Type;

template <typename WorkFn, bool TakesToken>
struct WorkRawType {
    using Type = std::invoke_result_t<WorkFn>;
};

template <typename WorkFn>
struct WorkRawType<WorkFn, true> {
    using Type = std::invoke_result_t<WorkFn, const CancelToken&>;
};

template <typename Raw>
Result<ResultValueType<Raw>> normalizeResult(Raw&& value) {
    using Decayed = std::decay_t<Raw>;
    using Value = ResultValueType<Raw>;
    if constexpr (IsResult<Decayed>::value) {
        return std::forward<Raw>(value);
    } else {
        Result<Value> result;
        result.ok = true;
        result.value = std::forward<Raw>(value);
        return result;
    }
}

template <typename Value, typename WorkFn>
Result<Value> invokeWork(WorkFn& work, const CancelToken& token) {
    constexpr bool TakesToken = std::is_invocable_v<WorkFn, const CancelToken&>;
    if constexpr (TakesToken) {
        if constexpr (std::is_void_v<std::invoke_result_t<WorkFn, const CancelToken&>>) {
            work(token);
            Result<void> result;
            result.ok = true;
            return result;
        } else {
            return normalizeResult(work(token));
        }
    } else {
        if constexpr (std::is_void_v<std::invoke_result_t<WorkFn>>) {
            work();
            Result<void> result;
            result.ok = true;
            return result;
        } else {
            return normalizeResult(work());
        }
    }
}

template <typename WorkFn, typename ThenFn>
bool start(std::string key, bool restart, WorkFn work, ThenFn then) {
    using Work = std::decay_t<WorkFn>;
    constexpr bool takesToken = std::is_invocable_v<Work, const CancelToken&>;
    using Raw = typename WorkRawType<Work, takesToken>::Type;
    using Value = ResultValueType<Raw>;

    const TaskStart task = beginTask(key, restart);
    if (!task.accepted) {
        return false;
    }

    enqueueWorker([
        key = std::move(key),
        generation = task.generation,
        token = task.token,
        work = std::move(work),
        then = std::move(then)
    ]() mutable {
        if (token.canceled()) {
            finishTask(key, generation, Status::Canceled, {});
            return;
        }

        Result<Value> result = invokeWork<Value>(work, token);
        Status finalStatus = result.ok ? Status::Done : Status::Failed;
        if (token.canceled()) {
            finalStatus = Status::Canceled;
        }

        std::function<void()> completion;
        if (finalStatus != Status::Canceled) {
            completion = [then = std::move(then), result = std::move(result)]() mutable {
                then(result);
            };
        }
        finishTask(key, generation, finalStatus, std::move(completion));
    });

    return true;
}

} // namespace detail

/** @brief 构造成功的异步结果；有值重载保存转发后的值。 */
template <typename T>
Result<std::decay_t<T>> success(T&& value) {
    Result<std::decay_t<T>> result;
    result.ok = true;
    result.value = std::forward<T>(value);
    return result;
}

/** @brief 构造成功的异步结果；有值重载保存转发后的值。 */
inline Result<void> success() {
    Result<void> result;
    result.ok = true;
    return result;
}

/** @brief 构造失败的异步结果并保存错误说明。 */
template <typename T>
Result<T> failure(std::string error) {
    Result<T> result;
    result.ok = false;
    result.error = std::move(error);
    return result;
}

/** @brief 构造失败的异步结果并保存错误说明。 */
inline Result<void> failure(std::string error) {
    Result<void> result;
    result.ok = false;
    result.error = std::move(error);
    return result;
}

/**
 * @brief 按稳定 key 启动一次后台工作；已启动的同键任务不会重复运行。
 * @param key 任务稳定键；已注册的同键任务不会重复启动。
 * @param work 后台工作，可无参或接受 const CancelToken&；不可直接操作 UI。
 * @param then 在 UI 派发阶段接收 Result<T>；取消或旧代结果不再调用。
 * @return 是否接受启动请求。
 * @note 回调按值保存；所捕获引用必须活到异步工作或完成回调结束。
 */
template <typename WorkFn, typename ThenFn>
bool runOnce(std::string key, WorkFn work, ThenFn then) {
    return detail::start(std::move(key), false, std::move(work), std::move(then));
}

/**
 * @brief 取消同键旧代任务并启动新代；旧结果不会覆盖新请求。
 * @param key 需要替换的任务键。
 * @param work 新一代后台工作；旧工作只会收到协作取消标记。
 * @param then 新一代结果的 UI 回调；捕获引用须保持有效。
 * @return 是否接受新任务。
 */
template <typename WorkFn, typename ThenFn>
bool restart(std::string key, WorkFn work, ThenFn then) {
    return detail::start(std::move(key), true, std::move(work), std::move(then));
}

/** @brief 读取指定 key 的异步状态；未注册时为 Idle。 */
Status status(const std::string& key);
/** @brief 查询指定 key 的任务是否仍在运行。 */
bool running(const std::string& key);
/** @brief 发出协作取消请求；任务通过 CancelToken 检查后自行结束。 */
bool cancel(const std::string& key);
/** @brief 移除已完成、失败或取消的任务记录，使 key 可重用；运行中或不存在的任务返回 false。 */
bool forget(const std::string& key);
/** @brief 在 UI 线程派发已完成任务的回调；至少执行一个回调时返回 true。 */
bool dispatchReady();
/** @brief 停止服务并释放所持资源；应在所属运行环境退出前调用。 */
void shutdown();

} // namespace core::async
