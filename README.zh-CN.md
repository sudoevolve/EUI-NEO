# EUI-NEO

<p align="center">
  <img src="assets/icon.svg" width="104" alt="EUI icon">
</p>

<p align="center">
  <a href="https://github.com/sudoevolve/EUI-NEO/releases"><img alt="Release" src="https://img.shields.io/github/v/release/sudoevolve/EUI-NEO?include_prereleases&sort=semver"></a>
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-Apache%202.0-blue"></a>
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white">
  <img alt="CMake 3.14+" src="https://img.shields.io/badge/CMake-3.14%2B-064F8C?logo=cmake&logoColor=white">
  <img alt="OpenGL / Vulkan" src="https://img.shields.io/badge/OpenGL%20%2F%20Vulkan-rendering-5586A4?logo=vulkan&logoColor=white">
  <img alt="GLFW / SDL2" src="https://img.shields.io/badge/GLFW%20%2F%20SDL2-windowing-111111">
  <a href="https://github.com/sudoevolve/EUI-NEO/stargazers"><img alt="GitHub stars" src="https://img.shields.io/github/stars/sudoevolve/EUI-NEO?style=flat"></a>
</p>

<p align="center">
  <a href="README.md">English</a>
  ·
  <a href="https://sudoevolve.github.io/EUI-NEO/">官网</a>
  ·
  <a href="https://atomgit.com/sudoevolve/EUI-NEO">AtomGit镜像</a>
</p>

EUI-NEO 是一款轻量、开源的跨平台 C++17 桌面 UI 框架，支持 Windows、macOS 和 Linux。用 CMake 即可接入现有工程，无需安装 Qt 或 Flutter SDK。表格、图表、菜单等控件内置，默认使用 GLFW 和 OpenGL，构建时可选 SDL2 和 Vulkan。

## 预览

|                               |                               |
| ----------------------------- | ----------------------------- |
| ![preview 1](docs/assets/images/screenshot-1.jpg)  | ![preview 2](docs/assets/images/screenshot-2.jpg)  |
| ![preview 3](docs/assets/images/screenshot-3.jpg)  | ![preview 4](docs/assets/images/screenshot-4.jpg)  |
| ![示例 1](docs/assets/images/example-1.jpg) | ![示例 2](docs/assets/images/example-2.jpg) |

## 快速开始

环境要求：

- CMake 3.14+
- 支持 C++17 的编译器：MSVC 19.29+（Visual Studio 2019 16.11+）、GCC/MinGW-w64 12+ 或 Clang 14+
- Windows 构建需要 Windows SDK。macOS 构建需要 Xcode Command Line Tools，并且 CMake 能检测到 CURL。
- Linux 默认使用 GLFW + OpenGL，需安装 OpenGL/EGL、CURL、X11、Wayland 和 xkbcommon 开发包。默认启用的系统托盘还需要 GLib/GIO。见 [Ubuntu/Debian 安装命令](docs/guides/integration.md#linux-配置阶段提示缺少系统库)。

SDL2 和 Vulkan 由构建配置选择。SDL2 需要开发包，或使用允许下载依赖的构建模式。Vulkan 需要构建机安装 Vulkan SDK 和 `glslangValidator`。修改默认后端前请查看[集成指南](docs/guides/integration.md)。

在项目根目录用 Git 拉取 AtomGit 的默认分支。

```sh
git clone https://atomgit.com/sudoevolve/EUI-NEO.git 3rd/EUI-NEO
```

在项目根目录创建 `CMakeLists.txt`。

```cmake
cmake_minimum_required(VERSION 3.14)
project(MyProject LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(3rd/EUI-NEO)

add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

`main.cpp`：

```cpp
#include "eui_neo.h"
#include <string>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const DslAppConfig config = DslAppConfig{}
        .title("My App")
        .pageId("my_app")
        .windowSize(960, 640);
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    ui.column("root")
        .size(screen.width, screen.height)
        .padding(32.0f)
        .content([&] {
            auto* count = &ui.state<eui::Signal<unsigned>>("count");
            ui.text("title").text("Clicks: " + std::to_string(count->get())).fontSize(28.0f);
            components::button(ui, "add").text("+1").size(120, 40)
                .onClick([count] { count->set(count->peek() + 1); });
        });
}

} // namespace app
```

`get()` 在 `compose` 中订阅计数变化，按钮回调用 `peek()` 读取当前值，`set()` 写入新值后自动请求刷新。只需更新一个区域时，参见[局部重组](docs/guides/state.md#让-signal-只刷新一个区域)。示例中的按钮在语句结束时[自动构建](docs/guides/components.md#组件什么时候生成)。

[F12 布局检查器](docs/guides/layout.md#布局调试器)默认关闭。需要时在主窗口 `DslAppConfig` 或子窗口 `DslWindowConfig` 上分别设置 `.layoutInspector(true)`。Gallery 已开启，按 **F12** 选中控件后可查看尺寸和边距，用 **Starter** 复制基础示例，或用 **Copy C++** 复制原始声明。

构建：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Windows 使用 Visual Studio 生成器时运行：

```powershell
.\build\Release\my_app.exe
```

Linux 或 macOS 运行：

```sh
./build/my_app
```

`eui_neo_configure_app()` 会加入所选 GLFW/SDL2 入口、链接 `eui::neo`、设置平台可执行文件选项并部署运行资源。应用不需要引用 `core/` 下的文件。

Release SDK 使用同一套目标配置：

```cmake
find_package(EuiNeo CONFIG REQUIRED)
add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

安装、`FetchContent` 和 SDL2/Vulkan 选择见 [集成指南](docs/guides/integration.md)。构建本仓库和平台依赖见 [开发与发布](docs/development/build-and-release.md)。

## 可选模块

可选功能模块位于 `modules/`，详细说明见 [模块指南](docs/guides/modules.md)。

科学绘图通过 `eui::module_plot` 提供曲线、热力图、等高线、矢量场、三维/体数据、采集波形及 PNG/SVG/PDF 导出。模块默认关闭；需设置 `EUI_ENABLE_MODULES=ON` 和 `EUI_ENABLE_PLOT=ON` 并显式链接该 target。接入方式及后端限制见[科学绘图](docs/guides/modules.md#科学绘图)。

## 目录结构

```text
assets/       字体、PNG、SVG 和图标等运行资源
components/   基于 DSL 封装的通用组件
core/         DSL、Runtime、图元、文本、图片、网络和平台能力
docs/         使用指南、架构说明和开发文档
docs/internal/ 仓库计划、审查、验证记录和性能原始数据
examples/     短小、单页面的 API 演示
modules/      键盘、串口、绘图、FFmpeg 等可选模块及其示例、测试和构建规则
apps/         代码较长或多页面应用；每个应用使用独立目录和 app.cpp
include/      公共 include 路径：eui_neo.h 和 eui/* facade 头文件
tests/        probe 源码、fixture 应用和本地 benchmark 记录
3rd/          内置第三方构建源码和单文件依赖
```

## 文档

从[文档目录](docs/README.md)查找使用指南、架构说明、开发流程和仓库记录。历史审查、计划和性能数据保存在 `docs/internal/`。

- [官网案例与实机截图](https://sudoevolve.github.io/EUI-NEO/#cases) · [计数器源码](examples/eui_demo.cpp)
- [AI 接入参考](site/llms.txt) · [UI 复刻 Skill](docs/skills/eui-neo-ui-replicator/SKILL.md) · [Workshop 自定义控件指南](components/workshop/SKILL.md)
- [贡献与提交规范](CONTRIBUTING.md)
- [DSL 设计与当前实现](docs/guides/dsl.md)
- [组件](docs/guides/components.md)
- [桌面表单、菜单与数据选择](docs/guides/desktop-ui.md)
- [模块](docs/guides/modules.md)
- [状态模型](docs/guides/state.md)
- [布局](docs/guides/layout.md)
- [事件](docs/guides/events.md)
- [动画](docs/guides/animation.md)
- [异步](docs/guides/async.md)
- [渲染后端架构与流程](docs/architecture/rendering.md)
- [保留层缓存](docs/architecture/retained-layers.md)
- [图片](docs/guides/images.md)
- [音频](docs/guides/audio.md)
- [网络](docs/guides/network.md)
- [平台能力](docs/guides/platform.md)
- [集成指南](docs/guides/integration.md)
- [Shadertoy 底层图元](docs/guides/shadertoy.md)
- [开发与发布](docs/development/build-and-release.md)

## 许可

EUI-NEO 的原创源码采用 Apache License 2.0。`3rd/` 下的第三方代码、CMake 可选联网拉取的构建期依赖，以及 `assets/` 下随项目分发的字体和图标字体，遵循各自上游许可证和版权声明。

## 贡献者致谢

感谢所有为 EUI-NEO 提交代码、完善文档、报告问题和提供建议的贡献者。

<a href="https://github.com/sudoevolve/EUI-NEO/graphs/contributors">
  <img alt="EUI-NEO 贡献者" src="https://contrib.rocks/image?repo=sudoevolve/eui-neo&max=100&columns=10">
</a>

## 作者信息

求职中，正在寻找嵌入式开发、Linux 应用开发或 Qt 开发相关岗位，欢迎交流与推荐。
