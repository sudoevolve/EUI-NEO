# 平台能力

应用包含 `eui_neo.h`，通过 `app::openWindow` 创建 DSL 子窗口，通过 `eui::platform` 调用系统对话框和 URL 处理程序。窗口管理器接管拖动和缩放的接口在 `eui::window`。

## 子窗口与共享状态

在按钮等事件回调里调用 `app::openWindow`。窗口请求会排队处理，直接在 `compose` 中无条件打开窗口会在每次重组时重复创建。下面的函数接收应用持有的计数，子窗口读取同一个 Signal。

```cpp
void openPreview(eui::Signal<unsigned>& count) {
    auto config = app::DslWindowConfig{}
        .title("Preview").pageId("preview")
        .logicalWindowSize(360, 180);
    app::openWindow(config, [&count](eui::Ui& ui, const eui::Screen&) {
        ui.text("value").position(24, 24).fontSize(32)
            .text(std::to_string(count.get()));
    });
}
```

各窗口有独立的 `ui.state`。共享模型必须在所有预览窗口关闭前保持有效，不能把临时变量或可被卸载的页面状态借给子窗口。UI 线程写入共享 Signal 后，已订阅的窗口会收到更新请求。见[多窗口预览源码](https://sudoevolve.github.io/EUI-NEO/#case/multi_window)。

子窗口继承应用的 `uiScale`。需要阻止父窗口输入时设置 `.modal(true)`。F12 布局检查器默认关闭，子窗口要在自己的配置上显式设置 `.layoutInspector(true)`。拖入文件的窗口回调由各窗口通过 `.onFileDrop(...)` 指定，详见[文件拖放](events.md#filedropevent)。

## 系统托盘

应用默认不驻留托盘。在主窗口的 `DslAppConfig` 上添加 `.tray(true)` 可请求启用，见[串口工具](../../modules/serial/examples/serial_tool.cpp)。`.trayTitle(...)` 和 `.trayIcon(...)` 分别指定托盘标题和图标路径，留空时沿用窗口标题和图标。

托盘初始化成功且没有打开的子窗口时，关闭主窗口会隐藏窗口并释放图形资源。托盘菜单的 **Show** 恢复窗口并请求完整重绘，**Exit** 退出应用。最小化仍由窗口系统处理。

Linux 构建默认启用托盘支持，优先使用 GLib/GIO，也可使用 GTK3 和 libappindicator 后端。构建时设置 `-DEUI_ENABLE_TRAY=OFF` 可省去托盘依赖。应用中的 `.tray(true)` 需要对应的后端支持。

## 打开 URL

```cpp
eui::platform::openUrl("https://github.com/sudoevolve/EUI-NEO");
```

平台实现：

- Windows：`ShellExecuteA`
- macOS：`open`
- Linux：`xdg-open`

返回 `true` 表示系统接受了打开请求，不代表目标 URL 一定加载成功。

## 文件选择

保存和目录选择复用相同结果结构，区分 Selected / Cancelled / Failed：

```cpp
eui::platform::FileDialogOptions options;
options.prompt = "保存采样数据";
options.defaultFileName = "samples.csv";
options.allowedExtensions = {"csv"};
auto save = eui::platform::saveFileDialog(options);
if (save.selected()) { /* 调用方负责写入 save.paths.front() */ }
auto folder = eui::platform::selectDirectoryDialog();
```

`chooseSaveFile(...)`、`chooseDirectory(...)` 是返回单个路径的简便接口，取消和失败均返回空字符串。`.mode` 也可用于 `openFileDialog(options)`。保存模式强制单选；`defaultFileName` 仅用于保存，`initialDirectory` 设置初始目录，`parent` 可绑定父窗口（Windows）。

Windows 使用原生保存对话框（含覆盖确认和默认扩展名）及 COM 目录选择器；macOS 使用系统 AppleScript 对话框；Linux 使用 zenity / kdialog。目录模式忽略扩展名过滤。对话框只返回路径，不创建文件或目录；保存后仍需检查实际写入错误。macOS 保存不限制扩展名，跨平台调用方应自行校验文件名。

推荐使用 `openFileDialog(...)`，它能区分选中、取消和失败：

```cpp
const eui::platform::FileDialogResult result =
    eui::platform::openFileDialog({
        "Select image",
        {".png", ".jpg", ".jpeg", ".webp"},
        "assets",
        "Images"
    });

if (result.selected()) {
    const std::string path = result.paths.front();
}
```

当前公开 API：

```cpp
enum class FileDialogMode { OpenFile, SaveFile, Directory };

struct FileDialogOptions {
    std::string prompt;
    std::vector<std::string> allowedExtensions;
    std::string initialDirectory;
    std::string filterName;
    bool allowMultiple = false;
    FileDialogMode mode = FileDialogMode::OpenFile;
    std::string defaultFileName;
    eui::window::Handle parent = nullptr;
};

enum class FileDialogStatus {
    Selected,
    Cancelled,
    Failed
};

struct FileDialogResult {
    FileDialogStatus status = FileDialogStatus::Cancelled;
    std::vector<std::string> paths;
    std::string error;

    bool selected() const;
};

eui::platform::FileDialogResult openFileDialog(const FileDialogOptions& options = {});
eui::platform::FileDialogResult saveFileDialog(const FileDialogOptions& options = {});
eui::platform::FileDialogResult selectDirectoryDialog(const FileDialogOptions& options = {});
std::string chooseSaveFile(const FileDialogOptions& options = {});
std::string chooseDirectory(const FileDialogOptions& options = {});
std::string chooseFile(const FileDialogOptions& options = {});
std::vector<std::string> chooseFiles(const FileDialogOptions& options = {});
```

### 选项说明

- `prompt`：对话框标题或提示文本。为空时使用默认提示。
- `allowedExtensions`：允许选择的扩展名列表。可以写 `"png"`、`".png"` 或 `"*.png"`；内部会统一转换。为空表示不过滤。
- `initialDirectory`：初始目录。为空时由系统决定默认位置。
- `filterName`：过滤器显示名称，例如 `"Images"`、`"Text files"`。为空时使用通用名称。
- `allowMultiple`：是否允许多选。`chooseFiles(...)` 会自动打开多选；`chooseFile(...)` 会强制单选。
- `mode`：打开文件、保存路径或选择目录；保存模式强制单选。
- `defaultFileName`：保存模式的建议文件名；调用方仍需校验文件名和实际写入结果。
- `parent`：Windows 的父窗口绑定；其他平台当前忽略。

### 类型过滤

类型过滤是扩展名过滤，不做文件内容探测。例如：

```cpp
eui::platform::FileDialogOptions options;
options.prompt = "Select data file";
options.allowedExtensions = {".json", ".csv", ".txt"};
options.filterName = "Data files";
```

平台转换方式：

- Windows：原生 `GetOpenFileNameW` 过滤器，例如 `*.json;*.csv;*.txt`。
- macOS：AppleScript `choose file of type {"json", "csv", "txt"}`。
- Linux：`zenity --file-filter`，不可用时回退到 `kdialog` 过滤器。

Linux 子进程的 stdout 与 stderr 分开捕获：成功时只把 stdout 行作为所选路径，stderr 诊断不会混入
`paths`；失败时 stderr 会保留在 `FileDialogResult::error`。用户取消仍由工具退出码识别。

### 简单入口

不需要区分取消和失败时，可以使用兼容型入口：

```cpp
const std::string path = eui::platform::chooseFile({
    "Select file",
    {".txt", ".md"}
});

if (!path.empty()) {
    // user selected a file
}
```

多选：

```cpp
const std::vector<std::string> paths = eui::platform::chooseFiles({
    "Select files",
    {".png", ".jpg"}
});
```

`chooseFile(...)` 和 `chooseFiles(...)` 在用户取消或平台失败时都会返回空结果。需要展示错误信息时，使用 `openFileDialog(...)` 并检查 `result.status` / `result.error`。

### 结果处理

```cpp
const auto result = eui::platform::openFileDialog({
    "Select file",
    {".json"}
});

if (result.status == eui::platform::FileDialogStatus::Selected) {
    // result.paths
} else if (result.status == eui::platform::FileDialogStatus::Cancelled) {
    // user cancelled; usually no UI error needed
} else {
    // result.error contains a diagnostic message
}
```

## 交给窗口管理器的拖动移动 / 缩放

无边框窗口（`.decorated(false)`）自绘标题栏或边缘拖手时，不要用逐帧 `glfwSetWindowPos` /
`SDL_SetWindowPosition` 实现拖动：程序化移动以 ConfigureRequest 到达窗口管理器，X11 WM（如
Mutter）会把它钳制回工作区，窗口无法拖出屏幕边缘；原生 Wayland 则完全不允许客户端定位。正确
做法是在按下时把这次交互交给窗口管理器：

```cpp
titlebar.onPress([] {
    if (eui::window::beginWindowMove(window)) {
        // compositor 已接管：停用自己的拖动循环
    } else {
        // 平台不支持（返回 false），继续使用程序化回退
    }
});

resizeHandle.onPress([] {
    eui::window::beginWindowResize(window, eui::window::WindowResizeEdge::BottomRight);
});
```

- X11：发送 EWMH `_NET_WM_MOVERESIZE`，由 WM 执行交互式移动/缩放，允许拖出屏幕边缘并享受
  原生贴边分屏。
- Windows / macOS / SDL2 非 X11：当前返回 `false`，程序化回退保持原行为。
- Wayland：bundled GLFW 的 xdg-shell 窗口可在左键按下后、对应释放前使用有效 seat serial 调用
  `xdg_toplevel.move/resize`，包括 EUI `onPress` 派发期间。libdecor 窗口、外部 GLFW、SDL2 Wayland
  和释放之后的调用仍返回 `false`，应用应保留程序化回退。

## 平台依赖

系统文件对话框使用以下平台接口和工具。

- Windows：使用系统 Common Dialog，不需要额外运行时工具。
- macOS：使用系统 `osascript` 调用 `choose file`、`choose file name` 或 `choose folder`。
- Linux：优先使用 `zenity`，失败时尝试 `kdialog`。两者都不可用时，`openFileDialog(...)` 返回 `FileDialogStatus::Failed`。

## 当前限制

- 对话框只处理本地路径，不提供远程文件系统浏览或文件写入。
- 父窗口绑定仅在 Windows 实现；macOS 保存模式不强制扩展名过滤。
- 文件选择是阻塞式系统对话框。适合在按钮点击回调里调用；不要在每帧 compose/update 中调用。
