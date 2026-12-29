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
  <a href="README.zh-CN.md">简体中文</a>
  ·
  <a href="https://sudoevolve.github.io/EUI-NEO/">Website</a>
</p>

EUI-NEO is a lightweight, open-source C++17 desktop UI framework for Windows, macOS, and Linux. Add it to an existing CMake project without installing Qt or the Flutter SDK. Tables, charts, and menus come built in. The default build uses GLFW and OpenGL, with SDL2 and Vulkan available as build-time options.

## Preview

|  |  |
| --- | --- |
| ![preview 1](docs/assets/images/screenshot-1.jpg) | ![preview 2](docs/assets/images/screenshot-2.jpg) |
| ![preview 3](docs/assets/images/screenshot-3.jpg) | ![preview 4](docs/assets/images/screenshot-4.jpg) |
| ![example 1](docs/assets/images/example-1.jpg) | ![example 2](docs/assets/images/example-2.jpg) |

## Quick Start

Requirements:

- CMake 3.14+
- A C++17 compiler: MSVC 19.29+ (Visual Studio 2019 16.11+), GCC/MinGW-w64 12+, or Clang 14+
- Windows builds need the Windows SDK. macOS builds need Xcode Command Line Tools and a CMake-detectable CURL installation.
- The default Linux build uses GLFW + OpenGL and needs development packages for OpenGL/EGL, CURL, X11, Wayland, and xkbcommon. Tray support is on by default and requires GLib/GIO. See the [Ubuntu/Debian install command](docs/guides/integration.md#linux-配置阶段提示缺少系统库).

SDL2 and Vulkan are build-time choices. SDL2 needs its development package or a dependency mode that allows CMake to fetch it. Vulkan needs the Vulkan SDK and `glslangValidator` on the build machine. See the [integration guide](docs/guides/integration.md) before changing the defaults.

Clone the default branch from AtomGit in your project root.

```sh
git clone https://atomgit.com/sudoevolve/EUI-NEO.git 3rd/EUI-NEO
```

Create `CMakeLists.txt` in the project root.

```cmake
cmake_minimum_required(VERSION 3.14)
project(MyProject LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(3rd/EUI-NEO)

add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

`main.cpp`:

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

`get()` subscribes the page during `compose`. The click handler reads the count with `peek()` and calls `set()` to schedule a refresh. Use [local recomposition](docs/guides/state.md#让-signal-只刷新一个区域) to update a single region. The button [builds automatically](docs/guides/components.md#组件什么时候生成) at the end of the statement.

The [F12 layout inspector](docs/guides/layout.md#布局调试器) is off by default. Set `.layoutInspector(true)` separately on the main `DslAppConfig` or a child `DslWindowConfig`. Gallery enables it. Press **F12** and select a control to check its size and spacing. Choose **Starter** for a minimal snippet or **Copy C++** for the original declaration.

Build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

On Windows with the Visual Studio generator, run:

```powershell
.\build\Release\my_app.exe
```

On Linux or macOS, run:

```sh
./build/my_app
```

`eui_neo_configure_app()` adds the selected GLFW/SDL2 entry point, links `eui::neo`, applies platform executable settings, and deploys the runtime assets. The application does not reference files under `core/`.

The release SDK supports the same target setup:

```cmake
find_package(EuiNeo CONFIG REQUIRED)
add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

See the [Integration Guide](docs/guides/integration.md) for installation, `FetchContent`, and SDL2/Vulkan selection. See [Development And Release](docs/development/build-and-release.md) for building this repository and dependency requirements.

## Optional Modules

Optional feature modules live under `modules/` and are documented in the [Modules Guide](docs/guides/modules.md).

Scientific plotting is available as `eui::module_plot`: XY plots, heatmaps, contours, vector fields, 3D/volume views, acquisition waveforms, and PNG/SVG/PDF export. It is disabled by default; set `EUI_ENABLE_MODULES=ON` and `EUI_ENABLE_PLOT=ON`, then link this target explicitly. See [Scientific Plotting](docs/guides/modules.md#科学绘图) for setup and backend limits.

## Project Layout

```text
assets/       Runtime assets: fonts, PNG, SVG, and icons
components/   Reusable UI components built on top of the DSL
core/         DSL, Runtime, primitives, text, image, network, and platform code
docs/         User guides, architecture, and development documentation
docs/internal/ Repository plans, reviews, validation records, and benchmark data
examples/     Short, single-screen API demonstrations
modules/      Optional modules with their own examples, tests, and build rules (keyboard, serial, plot, FFmpeg)
apps/         Longer or multi-page applications; each app lives in its own folder
include/      Public include path: eui_neo.h and eui/* facade headers
tests/        Probe sources, fixture apps, and local benchmark notes
3rd/          Vendored third-party build sources and single-file dependencies
```

## Docs

Start with the [Documentation Index](docs/README.md). It separates application guides, architecture, development workflows, and repository records. Historical reviews, plans, and benchmark data live under `docs/internal/`.

- [Examples with native screenshots](https://sudoevolve.github.io/EUI-NEO/#cases) · [Counter source](examples/eui_demo.cpp)
- [LLM reference](site/llms.txt) · [UI replication skill](docs/skills/eui-neo-ui-replicator/SKILL.md) · [Workshop custom controls](components/workshop/SKILL.md)
- [Contribution Guidelines](CONTRIBUTING.md)
- [DSL Design And Current Implementation](docs/guides/dsl.md)
- [Components](docs/guides/components.md)
- [Desktop Forms, Menus And Data Selection](docs/guides/desktop-ui.md)
- [Modules](docs/guides/modules.md)
- [State Model](docs/guides/state.md)
- [Layout](docs/guides/layout.md)
- [Events](docs/guides/events.md)
- [Animation](docs/guides/animation.md)
- [Async](docs/guides/async.md)
- [Render Backend Architecture And Pipeline](docs/architecture/rendering.md)
- [Retained Layer Cache](docs/architecture/retained-layers.md)
- [Images](docs/guides/images.md)
- [Audio](docs/guides/audio.md)
- [Network](docs/guides/network.md)
- [Platform Capabilities](docs/guides/platform.md)
- [Integration Guide](docs/guides/integration.md)
- [Shadertoy Primitive](docs/guides/shadertoy.md)
- [Development And Release](docs/development/build-and-release.md)

## License

EUI-NEO's original source code is licensed under the Apache License 2.0. Third-party code under `3rd/`, optional build-time dependencies fetched by CMake, and bundled fonts or icon fonts under `assets/` follow their respective upstream licenses and copyright notices.

## Contributors

Thank you to everyone who has contributed code, improved the documentation, reported issues, or shared feedback with EUI-NEO.

<a href="https://github.com/sudoevolve/EUI-NEO/graphs/contributors">
  <img alt="EUI-NEO contributors" src="https://contrib.rocks/image?repo=sudoevolve/eui-neo&max=100&columns=10">
</a>

## About the author

Open to work. I am looking for opportunities in embedded systems, Linux application development, or Qt development. Referrals and opportunities are welcome.
