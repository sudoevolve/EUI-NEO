# 集成指南

外部项目通过 CMake 引入 EUI-NEO。以下示例只需两个文件。

```text
CMakeLists.txt
main.cpp
```

准备 CMake 3.14+ 和 C++17 编译器。FetchContent 示例还需要 Git。Windows 需要 Windows SDK，macOS 需要 Xcode Command Line Tools 和 CURL。Linux 默认构建依赖 OpenGL/EGL、CURL、X11、Wayland、xkbcommon 和 GLib/GIO，见[系统包安装命令](#linux-配置阶段提示缺少系统库)。

`eui_neo_configure_app()` 为目标添加窗口入口、输入处理、渲染后端、平台链接选项和运行资源。应用实现 `app::dslAppConfig()` 和 `app::compose()`，无需自写窗口主循环。升级 SDK 时，请用配套的头文件和库重新编译依赖目标。

应用主窗口和 DSL 子窗口在首次有效内容绘制完成后、紧接首次提交之前显示，`onStart` 执行时窗口仍隐藏。
请让入口管理初次显示，避免在 `onStart` 或首次 `compose` 中直接调用原生显示窗口接口。
输入或 `compose` 回调改变窗口尺寸时，入口会按新尺寸进行一次零时间更新后再绘制；若尺寸再次变化，则保留重绘请求并唤醒下一帧，
不会把旧尺寸帧提交到新 drawable。显示后立即提交已准备的帧，并请求完整重绘以处理映射可能造成的缓冲失效。

## 选择接入方式

| 方式                 | 适合场景                    | EUI-NEO 来源            |
| -------------------- | --------------------------- | ----------------------- |
| FetchContent（推荐） | 新项目、希望 CMake 自动下载 | CMake 在配置时拉取源码  |
| `3rd/EUI-NEO` 源码 | 需要调试或固定源码副本      | 项目目录中的源码        |
| Release SDK          | 正式项目、固定发布版本      | 已安装的库和 CMake 配置 |

三种方式最终使用同一个目标和同一个应用入口：

```cmake
add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

## 统一的 `main.cpp`

下面的应用代码适用于三种接入方式：

```cpp
#include "eui_neo.h"
#include <string>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const DslAppConfig config = DslAppConfig{}
        .title("My App")
        .pageId("my_app")
        .appId("my_app")
        .logicalWindowSize(480, 320)
        .clearColor("#F5F7FC");
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    auto* count = &ui.state<eui::Signal<unsigned>>("count");
    auto theme = components::theme::light();
    theme.primary = "#4867DA";
    ui.column("root")
        .size(screen.width, screen.height)
        .align(eui::Align::CENTER, eui::Align::CENTER)
        .gap(12)
        .content([&] {
            ui.text("value").fontSize(48).color(theme.primary)
                .text(std::to_string(count->get()));
            components::button(ui, "add").theme(theme).text("+1")
                .onClick([count] { count->set(count->peek() + 1); });
            components::button(ui, "reset").theme(theme, false).text("Reset")
                .onClick([count] { count->set(0); });
        });
}

} // namespace app
```

`get()` 在组合时订阅计数变化。按钮回调运行在 UI 线程，`set()` 写入新值后会请求刷新。需要控制局部重组范围时，参见[状态模型](state.md)。临时组件在语句结束时自动构建，命名构建器的顺序和取消规则见[组件指南](components.md#组件什么时候生成)。

## 方式一：FetchContent（推荐）

项目结构：

```text
my-project/
├─ CMakeLists.txt
└─ main.cpp
```

`CMakeLists.txt`：

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES C CXX)

include(FetchContent)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

FetchContent_Declare(eui_neo
    GIT_REPOSITORY https://atomgit.com/sudoevolve/EUI-NEO.git
    GIT_TAG main
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(eui_neo)

add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

`GIT_TAG main` 跟随 AtomGit 的默认分支。首次配置由 CMake 拉取源码。已有本地副本时，可使用方式二。

构建运行：

Windows（Visual Studio）：

```powershell
cmake -S . -B build
cmake --build build --config Release --parallel
.\build\Release\my_app.exe
```

Linux/macOS：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/my_app
```

## 方式二：使用 `3rd/EUI-NEO` 源码

在项目根目录拉取源码。已有 `3rd/EUI-NEO` 目录时可跳过这一步。

```sh
git clone https://atomgit.com/sudoevolve/EUI-NEO.git 3rd/EUI-NEO
```

项目结构：

```text
my-project/
├─ 3rd/
│  └─ EUI-NEO/
├─ CMakeLists.txt
└─ main.cpp
```

`CMakeLists.txt`：

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(3rd/EUI-NEO)

add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

这种方式适合调试框架源码、离线构建，或需要对 EUI-NEO 做本地修改的项目。

## 方式三：Release SDK / `find_package`

从[最新发布页](https://github.com/sudoevolve/EUI-NEO/releases/latest)下载与目标平台和架构匹配的 `sdk` 包。解压后将 `CMAKE_PREFIX_PATH` 指向包含 `include/`、`lib/` 和 `share/` 的目录。`runtime` 包用于运行 Gallery 等示例。

项目中的 `CMakeLists.txt`：

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(EuiNeo CONFIG REQUIRED)

add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

配置和构建：

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/eui-neo-sdk -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Windows 使用 Visual Studio 生成器时：

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/path/to/eui-neo-sdk"
cmake --build build --config Release --parallel
.\build\Release\my_app.exe
```

## 后端选择

默认配置是 GLFW + OpenGL。以下选项适用于从源码构建框架。已编译的 SDK 使用打包时选定的后端。每种后端组合使用独立构建目录。

```sh
# SDL2 窗口后端
cmake -S . -B build-sdl2 -DEUI_WINDOW_BACKEND=sdl2

# Vulkan 渲染后端
cmake -S . -B build-vulkan -DEUI_RENDER_BACKEND=vulkan

# SDL2 + Vulkan
cmake -S . -B build-sdl2-vulkan \
    -DEUI_WINDOW_BACKEND=sdl2 \
    -DEUI_RENDER_BACKEND=vulkan
```

- GLFW 通常由 EUI-NEO 的内置依赖提供。
- SDL2 需要系统 SDL2 开发包；`FetchContent` 模式下 CMake 可按依赖配置拉取 SDL2。
- Vulkan 构建机需要 Vulkan SDK 和对应的 `glslangValidator`；目标机需要 Vulkan loader 与显卡驱动。
- Linux 如果不需要系统托盘，可以配置 `-DEUI_ENABLE_TRAY=OFF`，省去 GLib/GIO 开发依赖。

## 构建仓库自带示例

这属于 EUI-NEO 仓库开发，不是外部项目接入。配置仓库时打开对应选项：

```sh
cmake -S . -B build \
    -DEUI_BUILD_APPS=ON \
    -DEUI_BUILD_USER_APPS=ON
cmake --build build --target gallery --parallel
```

桌面表单、菜单与类型化表格的用法见[桌面指南](desktop-ui.md)。Visual Studio 等多配置生成器构建时需指定 `--config Release`。

复杂应用应放在 `apps/<name>/app.cpp`；外部单文件项目仍建议使用 `main.cpp`。

## 运行资源

`eui_neo_configure_app(my_app)` 会把 EUI-NEO 的 `assets/` 复制到可执行文件旁边。应用自己的图片、字体、JSON、fragment 和 SPIR-V 文件仍需由应用的 CMake 目标自行部署。

运行时使用 `eui::platform::resolveResourcePath("assets/...")` 查找资源时，不要求从项目根目录启动程序。

## 常见问题

### Windows 找不到入口点

必须调用：

```cmake
eui_neo_configure_app(my_app)
```

不要手动添加 `core/app/glfw_app_main.cpp` 或 `core/app/sdl2_app_main.cpp`。Visual Studio 构建后，程序通常位于：

```text
build/Release/my_app.exe
```

### Linux/macOS 找不到程序

单配置生成器通常输出到：

```text
build/my_app
```

请确认使用了对应的构建目录，并在 macOS 上通过 `./build/my_app` 启动，而不是 Windows 的 `.exe` 路径。

### Linux 配置阶段提示缺少系统库

默认的 Linux 构建使用 GLFW + OpenGL，并启用 X11、Wayland、GIO 托盘和音频支持。全新 Ubuntu / Debian 系统可以直接复制下面的命令安装所需开发包：

```sh
sudo apt-get update && sudo apt-get install -y \
  build-essential cmake git pkg-config ninja-build \
  libcurl4-openssl-dev libgl1-mesa-dev libegl1-mesa-dev \
  libx11-dev libxext-dev libxrandr-dev libxinerama-dev \
  libxcursor-dev libxi-dev libwayland-dev wayland-protocols \
  libxkbcommon-dev libglib2.0-dev
```

GLFW、glad、FreeType、zlib、libpng、md4c 和 miniaudio 已随 EUI-NEO 源码提供，不需要另外安装对应的开发包。`libasound2` 和 `libpulse0` 属于运行时音频库；如果目标机没有桌面音频环境，再安装：

```sh
sudo apt-get install -y libasound2 libpulse0
```

如果不需要系统托盘，可以在配置时关闭托盘支持，这样可以省略 `libglib2.0-dev`：

```sh
cmake -S . -B build -DEUI_ENABLE_TRAY=OFF
```

### F12 与诊断选项

Debug 和 Release 默认都将 F12 交给应用。主窗口需要检查布局时，在 `DslAppConfig` 链上添加 `.layoutInspector(true)`。子窗口使用自己的 `DslWindowConfig` 开关。Gallery 已开启检查器，支持选取节点、查看尺寸和复制声明，详见[布局调试器](layout.md#布局调试器)。

标题统计与自定义调试叠层独立配置，均不影响 F12。

Debug 构建默认会在窗口标题显示 FPS、CPU/GPU 和渲染统计。可以在配置中关闭：

```cpp
const DslAppConfig& dslAppConfig() {
    static const DslAppConfig config = DslAppConfig{}
        .title("My App")
        .showDebugStatsInTitle(false)
        .showDebugOverlay(false);
    return config;
}
```

Linux GLFW 应用的 `.appId(...)` 会在窗口创建前设置 Wayland `app_id` 和 X11 `WM_CLASS`，建议与安装的 `.desktop` 文件身份一致。此设置目前只由 GLFW 后端应用，SDL2 后端忽略。

标题统计默认每秒刷新一次，也可以调整刷新周期：

```cpp
static const DslAppConfig config = DslAppConfig{}
    .debugTitleInterval(0.5)
    .showDebugStatsInTitle(true);
```

需要布局边界或自定义性能标记时，可通过 `onDebugOverlay` 注入调试框。回调在业务 `compose` 完成后执行，不会改变业务状态；Release 构建默认不启用：

```cpp
static const DslAppConfig config = DslAppConfig{}
    .showDebugOverlay(true)
    .onDebugOverlay([](eui::Ui& ui, const eui::Screen& screen) {
        components::layoutDebugOverlay(ui, "debug.root", screen.width, screen.height, 8.0f, "root");
    });
```

### 进一步阅读

- [README 快速开始](../../README.zh-CN.md#快速开始)
- [开发与发布](../development/build-and-release.md)
- [Shadertoy 图元](shadertoy.md)
