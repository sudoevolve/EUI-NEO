# 异步任务

`app::async` 的工作函数在线程池执行，完成回调在 UI 线程派发。工作函数按值捕获输入并返回计算结果，在完成回调中更新仍存活的页面模型或 `eui::Signal<T>`。如果页面或 loader 可能提前销毁，请在销毁前取消任务，或用弱引用检查模型生命周期。

自建线程应通过线程安全的队列传递结果，用 `app::requestUpdate()` 唤醒 UI，再由 UI 线程取走数据。唤醒操作不提供数据同步，后台线程不能直接访问 `ui.state` 或读写 Signal。参见[状态模型](state.md)和[任务重启与取消示例](https://sudoevolve.github.io/EUI-NEO/#case/async_task)。

## 常用接口

任务使用非空字符串作为 key。同一应用的窗口共享任务记录。不同窗口需要独立任务时，把窗口或业务标识放进 key。

| `app::async` 接口 | 行为 |
| --- | --- |
| `runOnce(key, work, then)` | 仅当 key 为 `Idle` 时启动，返回是否接受任务 |
| `restart(key, work, then)` | 使同名旧任务的结果失效，返回是否接受新任务 |
| `status(key)` | 返回 `Status`，取值为 `Idle`、`Running`、`Done`、`Failed`、`Canceled` |
| `running(key)` | 等价于 `status(key) == Status::Running` |
| `cancel(key)` | 标记现有任务为取消，未找到 key 时返回 `false` |

`work` 可无参，也可接收 `const app::async::CancelToken&`。返回值可以是 `T`、`void` 或 `app::async::Result<T>`。`then` 接收 `Result<T>`，通过 `ok` 判断成功与否，成功时读取 `value`，失败时读取 `error`。`Result<void>` 没有 `value`。用 `success(value)`、`success()`、`failure<T>(message)` 或 `failure(message)` 构造结果。

## runOnce

`runOnce` 适合页面初始化加载、只请求一次的数据、缓存构建等场景。同一个 key 已经启动过后，后续 compose 再调用不会重复启动。

```cpp
app::async::runOnce(
    "load.config",
    [] {
        return readConfigFile();
    },
    [](const app::async::Result<std::string>& result) {
        if (result.ok) {
            configText = result.value;
        } else {
            configError = result.error;
        }
    });
```

## restart

`restart` 适合搜索、刷新、重新选择文件等场景。它会取消同 key 的旧任务结果，并启动一次新任务。

```cpp
components::button(ui, "refresh")
    .text(app::async::running("refresh.data") ? "Loading..." : "Refresh")
    .onClick([] {
        app::async::restart(
            "refresh.data",
            [] {
                return loadData();
            },
            [](const app::async::Result<std::string>& result) {
                if (result.ok) {
                    dataText = result.value;
                }
            });
    })
    .build();
```

## 失败结果

后台函数可以直接返回值，也可以返回 `app::async::Result<T>` 来表达失败。

```cpp
app::async::restart(
    "parse.file",
    [] {
        std::string text = readFile("data.json");
        if (text.empty()) {
            return app::async::failure<std::string>("File is empty.");
        }
        return app::async::success(text);
    },
    [](const app::async::Result<std::string>& result) {
        parseMessage = result.ok ? result.value : result.error;
    });
```

## 取消

`cancel(key)` 是协作取消，不会强杀正在执行的系统调用。长循环任务可以接收 `CancelToken` 并主动退出。

```cpp
app::async::restart(
    "scan.files",
    [](const app::async::CancelToken& token) {
        std::string summary;
        for (const std::string& path : filesToScan) {
            if (token.canceled()) {
                return app::async::failure<std::string>("Canceled.");
            }
            summary += scanOneFile(path);
        }
        return app::async::success(summary);
    },
    [](const app::async::Result<std::string>& result) {
        if (result.ok) {
            scanSummary = result.value;
        }
    });

components::button(ui, "cancel.scan")
    .text("Cancel")
    .onClick([] {
        app::async::cancel("scan.files");
    })
    .build();
```

如果任务被 `cancel` 或新的 `restart` 替换，旧任务完成后的回调不会再更新 UI。

派发前会核对任务身份，所以取消或替换也能拦截已经完成但尚未派发的旧结果。`cancel` 无法中断已经开始执行的回调。由 UI 线程协调取消和重启。需要再次使用同一个 key 时调用 `app::async::restart`，公共接口没有 `app::async::forget`。

## 框架内部复用

文本请求、网络图片和 Bing 每日图下载共用框架线程池。后台完成后唤醒当前窗口后端的事件循环，由 UI 线程派发回调。GLFW 和 SDL2 都走这条路径。
