# 开发与发布

本文记录 EUI-NEO 的本地开发、依赖模式、构建验证和 release 约定。目标是让每次改动都能被快速复现、审查和发布。

## 依赖模式

项目通过 `EUI_DEPS_MODE` 控制构建期依赖来源：

- `auto`：默认模式。GLFW / glad 依次尝试父项目已有 target、包管理器 target、本地 `3rd/` 和固定上游；SDL2 先查找系统包再拉取；其余 vendored 依赖优先使用本地源码，缺失时从固定上游拉取。
- `bundled`：严格离线模式。只使用 `3rd/` 下的源码，缺失依赖直接报错。
- `fetch`：强制联网模式。从固定上游地址拉取构建期依赖。

本地依赖按源码特征自动发现：将受支持的 GLFW、glad、tray、FreeType、zlib、libpng 或 MD4C 上游源码目录直接放到 `3rd/` 下一层即可，目录名和版本后缀不限，也不需要新增 CMake 配置。同一种库只能保留一个匹配目录。完整识别规则见 `3rd/README.md`。

内置和 fetch 下载的第三方依赖默认按静态链接构建，包括 GLFW、glad、FreeType、libpng 和 zlib。Release 包不再额外收集 GLFW DLL / dylib / so。只有选择系统 SDL2 包时，SDL2 仍可能按系统包提供的方式动态链接。

GLFW / glad 是可被父项目共享的边界依赖。作为子目录接入时，如果父项目已经在调用 `add_subdirectory(EUI-NEO)` 前创建了 `glfw` 或 `glad` target，EUI-NEO 会直接复用这些 target；否则才继续走 `find_package`、内置源码或 fetch 兜底。

`EUI_ENABLE_INSTALL` 顶层构建默认开启，作为子目录接入时默认关闭；父项目需要统一安装导出时再显式开启并负责公共依赖 target 的导出策略。

## 渲染后端选择

项目通过 `EUI_RENDER_BACKEND` 控制渲染后端：

- `opengl`：默认模式，使用 OpenGL。
- `auto`：自动模式。Vulkan SDK 存在时选择 Vulkan，否则回退 OpenGL。
- `vulkan`：强制 Vulkan；如果 SDK 不存在，配置阶段直接报错。

Vulkan 后端已作为正式渲染后端接入。需要测试 Vulkan 时使用：

```bash
cmake -S . -B build-vk
cmake --build build-vk --target gallery --parallel
```

默认构建不需要额外配置文件，也不会因为机器装了 Vulkan SDK 自动切到 Vulkan。

构建目录后缀会在首次配置时自动选择常见组合：

- `build`：GLFW + OpenGL。
- `build-sdl2`：SDL2 + OpenGL。
- `build-vk` / `build-vulkan`：GLFW + Vulkan。
- `build-sdl2-vk` / `build-sdl2-vulkan`：SDL2 + Vulkan。

已有构建目录的 CMake cache 优先级更高；切换后缀后如果没有生效，删除旧 build 目录，或显式传入 `-DEUI_WINDOW_BACKEND=...` / `-DEUI_RENDER_BACKEND=...`。

显式 OpenGL / Vulkan 对照测试推荐使用独立构建目录：

```bash
cmake -S . -B build
cmake --build build --target gallery --parallel
cmake -S . -B build-vk
cmake --build build-vk --target gallery --parallel
```

窗口后端默认是 GLFW。SDL2 不放进 `3rd/`，只有配置 `-DEUI_WINDOW_BACKEND=sdl2` 才参与构建：

- `EUI_DEPS_MODE=auto`：优先查找系统 SDL2 包，找不到时下载固定版本 SDL2。
- `EUI_DEPS_MODE=bundled`：SDL2 后端直接报错，因为没有 vendored SDL2。
- `EUI_DEPS_MODE=fetch`：下载固定版本 SDL2 并参与构建。

## CMake Targets

项目导出 `eui::neo`，默认构建静态库，`EUI_BUILD_SHARED=ON` 时构建动态库。顶层构建时 `EUI_BUILD_APPS` 和 `EUI_BUILD_USER_APPS` 默认开启，分别构建 `examples/*.cpp` 与已启用模块的示例，以及 `apps/` 下的较长/多页面应用；作为其他项目的子目录接入时，两者默认关闭，只提供库和辅助函数。核心 API 示例添加到 `examples/<name>.cpp`；模块示例添加到 `modules/<module>/examples/` 并由模块脚本注册；复杂应用添加到 `apps/<name>/app.cpp`。仓库示例通过 `eui_neo_configure_bundled_app()` 登记发布清单，FFmpeg 仍需显式开启独立开关。

[官网案例](https://sudoevolve.github.io/EUI-NEO/#cases)的独立源码和实机截图放在 `site/cases/`，由 `site/cases.js` 登记。官网从 `site/app.js` 生成各案例的 `CMakeLists.txt`，通过 FetchContent 从 AtomGit 拉取 `main`。这些案例不进入仓库的运行包清单。

- `eui::neo`：核心 DSL、Runtime、图元、组件可用的库 target。
- `eui_neo_configure_app(target)`：加入所选后端 app main、链接 `eui::neo`、配置平台可执行文件选项并复制 `assets/`。
- `eui_neo_copy_assets(target)`：只复制 EUI-NEO 自带运行资源。

多页面应用可在自己的 `cmake/Configure.cmake` 中补充模块链接或资源生成步骤；顶层发现并创建应用 target 后加载该脚本，`app_name` 和 `app_dir` 指向当前应用。

安装包方式额外导出 `EuiNeoConfig.cmake` 和 `EuiNeoTargets.cmake`。安装后外部项目使用：

```cmake
find_package(EuiNeo CONFIG REQUIRED)
add_executable(my_app main.cpp)
eui_neo_configure_app(my_app)
```

`add_subdirectory` 和安装包都提供 `eui::neo`、`eui_neo_configure_app()` 与 `eui_neo_copy_assets()`。SDK 同时安装所选后端 app main 和完整 `assets/`，外部应用不需要引用仓库内部路径。

Shadertoy 在 Vulkan 配置下提供三条构建期 helper：

```cmake
eui_compile_shadertoy(target
    SOURCE "effect.frag"
    OUTPUT "generated/effect.frag.spv"
    UNIFORMS "uAmount:float")
eui_compile_shadertoy_inline(target
    CONTENT "${inline_glsl}"
    OUTPUT "generated/inline.frag.spv"
    UNIFORMS "uAmount:float")
eui_compile_shadertoy_config(target
    CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/shaders/effect/config.json"
    ASSET_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
    OUTPUT_ROOT "${CMAKE_CURRENT_BINARY_DIR}/assets/shaders")
```

Vulkan 安装包导出 `eui::shadertoy_wrap` 和这三条 helper；其中配置 helper 从 JSON
自动发现全部 Pass 并生成对应 SPIR-V。OpenGL 配置/安装包不创建、
安装或探测它们。wrapper 与 SDK `glslangValidator` 只在构建机生成 SPIR-V，不传递到
`eui::neo` 的链接接口或运行包。应用也可直接提供预生成 SPIR-V，支持严格离线目标部署；
`UNIFORMS` 的名称和类型必须与 graph 一致。

## 模块化功能边界

大型功能、小众功能、平台相关功能、依赖较重的功能、实验性功能应优先放入 `modules/`，而不是直接进入核心库。这样可以避免普通应用被迫承担额外构建时间、依赖体积、平台适配和维护成本。

适合模块化的功能包括虚拟键盘、媒体播放/录制、串口设备、硬件集成、专用工具和只服务少数应用的高级能力。核心层只提供这些模块确实需要的通用钩子，例如可选构建发现、焦点保留、builder 透传或跨组件事件能力。

新增模块需要满足：模块目录缺失时不报错；不把必需依赖引入 `eui::neo`；示例和测试可选；应用侧 API 足够简单，可以通过实例化对象并填写基础属性接入。模块使用方式和开发约束见 [模块指南](../guides/modules.md)。

## 组件分层与放置

新增 UI 能力前先判断它属于 core、components、modules 还是 examples。不要因为“能复用”就直接放进核心组件；组件层应该保持通用、轻依赖、无业务语义。

| 类型 | 放置位置 | 适合内容 | 不应包含 |
| --- | --- | --- | --- |
| 基础图元 / Runtime 能力 | `core/`、`include/eui/*.h` | DSL primitive、布局、事件、动画、渲染、图片、网络 facade 等所有组件都可能用到的底层能力 | 某个组件的样式、业务页面、特定产品逻辑 |
| 基础组件 | `components/*.h` | button、input、checkbox、tabs、slider、scroll、card、panel、text、image 等小而稳定的通用控件 | 网络请求、文件系统业务、平台特定逻辑、示例数据 |
| 高级通用组件 | `components/*.h` | dialog、dropdown、datepicker、datatable、charts、markdown、carousel 等由多个基础图元/组件组合而成但仍然领域无关的控件 | 只服务某个 demo 的布局、固定文案、固定数据源 |
| 实验 / 风格化组件 | `components/workshop/*.h` | 复刻组件、强视觉风格组件、API 还在试验的新组件，例如 slide card、tilt card、特殊 switch | 被稳定 API 依赖的核心能力 |
| 可选大型功能 | `modules/<name>/` | 键盘、媒体、串口、硬件集成、平台适配较多或小众功能 | 默认核心库必须依赖的代码 |
| 核心 API 示例 | `examples/*.cpp` | 短小的单页面 demo、固定数据、组件组合展示 | 模块专属示例、可复用控件实现本体 |
| 模块示例与测试 | `modules/<module>/examples/`、`modules/<module>/tests/` | 模块集成演示与回归，由本模块注册 | 顶层按模块名特判依赖 |
| 应用层应用 | `apps/<name>/app.cpp`、`pages/`、`components/`、`assets/` | 代码较长、多页面、网络/业务流程或应用专属资源 | 可复用控件实现本体 |

基础组件和高级通用组件都可以通过 `components/components.h` 聚合暴露。新增稳定组件时需要把头文件加入 `components/components.h`；如果只是 workshop 实验组件，也可以先只在 `components/workshop/` 内维护，等 API、命名、状态模型和文档稳定后再提升为正式组件。

组件边界判断规则：

- 能用 `ui.rect` / `ui.text` / `ui.image` 等基础 DSL 表达且只出现一次，先放在应用层示例里。
- 被多个示例或页面复用，并且没有业务数据源、平台依赖、模块依赖，才放进 `components/`。
- 组件只负责 UI 状态、交互回调和渲染声明；业务状态、网络请求、文件读写、设备访问由调用方或模块负责。
- 高级组件可以组合基础组件，但基础组件不要反向依赖高级组件。
- `components/` 可以依赖 `core/` 和 `components/theme.h`，不要依赖 `examples/`、`apps/` 或 `modules/`。
- `components/workshop/` 里的组件必须保持可删除、可替换，不要让正式组件或 core 依赖 workshop。
- 强平台、强依赖、体积大、只给少数应用使用的能力放 `modules/`，不要塞进 `components/`。
- 示例中出现的固定颜色、图片、Bing 数据源、标题文案、页面导航，默认属于应用层；只有抽象成可配置属性后才适合进入组件。

新增组件最少需要同步：

- 在 `docs/guides/components.md` 记录用途、核心 API 和一个最小示例。
- 稳定组件加入 `components/components.h`；实验组件说明仍处在 `components/workshop/`。
- 风险较高的布局、输入、滚动、虚拟列表、文本或图片组件，补充对应 fixture 或至少说明手动验证 target。
- 如果组件实际需要可选依赖、平台能力或大型运行状态，重新评估是否应该改成 `modules/<name>/`。

## 编译器要求

发布包按以下编译器基线构建和验证：

- Windows MSVC 19.29 及以上（Visual Studio 2019 16.11+）。
- Windows MinGW-w64 GCC 12 及以上；TDM-GCC 10.x 不在支持范围内，建议使用 GCC 14+ 的 MinGW-w64 发行版。
- Linux GCC 12+ 或 Clang 14+；macOS 使用系统 Clang 14+。
- 所有配置都要求 C++17。较旧编译器可能能通过部分源码编译，但不保证 Windows SDK 头文件、标准库和链接行为兼容。

## 本地构建

macOS / Linux:

```sh
cmake -S . -B build
cmake --build build
./build/gallery
```

默认使用 GLFW 窗口后端和 OpenGL 渲染后端。OpenGL 开发文件不可用时，安装平台 OpenGL/windowing 开发包，或切到 Vulkan 构建目录：`cmake -S . -B build-vk`。

Windows / PowerShell:

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\gallery.exe
```

Linux（Ubuntu / Debian）依赖：

下面是一条可直接复制执行的完整安装命令，覆盖默认的 GLFW + OpenGL + Wayland/X11 + GIO 托盘 + 音频构建，也包含 SDL2、Vulkan 和 ShaderToy 构建工具。EUI-NEO 已内置 GLFW、glad、FreeType、zlib、libpng、md4c 和 miniaudio 源码，不需要另外安装这些库的开发包。

```sh
sudo apt-get update && sudo apt-get install -y \
  build-essential \
  cmake \
  git \
  pkg-config \
  ninja-build \
  libcurl4-openssl-dev \
  libgl1-mesa-dev \
  libegl1-mesa-dev \
  libx11-dev \
  libxext-dev \
  libxrandr-dev \
  libxinerama-dev \
  libxcursor-dev \
  libxi-dev \
  libwayland-dev \
  wayland-protocols \
  libxkbcommon-dev \
  libglib2.0-dev \
  libasound2 \
  libpulse0 \
  libsdl2-dev \
  libvulkan-dev \
  mesa-vulkan-drivers \
  vulkan-tools \
  python3 \
  glslang-tools
```

其中 `libsdl2-dev`、Vulkan 相关包和 `glslang-tools` 只在构建 SDL2/Vulkan 或 ShaderToy 目标时使用；不需要这些后端时也可以保留，它们不会改变默认 GLFW + OpenGL 选择。`libasound2` 和 `libpulse0` 是 miniaudio 在目标机上的音频运行库。

如果只构建默认 GLFW + OpenGL，不需要 SDL2/Vulkan 工具，可以使用精简命令：

```sh
sudo apt-get update && sudo apt-get install -y \
  build-essential cmake git pkg-config \
  libcurl4-openssl-dev libgl1-mesa-dev libegl1-mesa-dev \
  libx11-dev libxext-dev libxrandr-dev libxinerama-dev \
  libxcursor-dev libxi-dev libwayland-dev wayland-protocols \
  libxkbcommon-dev libglib2.0-dev libasound2 libpulse0
```

如果不需要 Linux 托盘，可在配置时关闭它，从而不必安装 `libglib2.0-dev`：

```sh
cmake -S . -B build -DEUI_ENABLE_TRAY=OFF
```

SDL2 后端使用系统包：

```sh
cmake -S . -B build-sdl2
cmake --build build-sdl2 --target gallery
```

SDL2 后端显式 fetch：

```sh
cmake -S . -B build-sdl2 -DEUI_DEPS_MODE=fetch
cmake --build build-sdl2 --target gallery
```

SDL2 需要固定渲染后端时，使用单独构建目录：

```sh
cmake -S . -B build-sdl2-vk
cmake --build build-sdl2-vk --target gallery
```

## 验证命令

常规改动至少验证严格离线构建：

```sh
cmake -S . -B /tmp/eui-bundled -DCMAKE_BUILD_TYPE=Release -DEUI_DEPS_MODE=bundled
cmake --build /tmp/eui-bundled --parallel
```

CMake package / install/export 改动需要额外验证安装包和消费方工程：

```sh
cmake -S . -B /tmp/eui-install-build -DCMAKE_BUILD_TYPE=Release -DEUI_BUILD_APPS=OFF
cmake --build /tmp/eui-install-build --parallel
cmake --install /tmp/eui-install-build --prefix /tmp/eui-install
cmake -S tests/consumers/find-package -B /tmp/eui-consumer -DCMAKE_PREFIX_PATH=/tmp/eui-install
cmake --build /tmp/eui-consumer --parallel
```

组件和布局改动建议额外打开视觉回归 fixture：

```sh
cmake -S . -B build-md4c-bundled-check -DEUI_DEPS_MODE=bundled -DEUI_BUILD_TEST_FIXTURES=ON
cmake --build build-md4c-bundled-check --target layout_regression_viewer text_alignment_viewer markdown_viewer loader_lifecycle_viewer complex_scroll_stress_viewer virtual_list_10m_viewer --parallel
ctest --test-dir build-md4c-bundled-check -L unit --output-on-failure
./build-md4c-bundled-check/layout_regression_viewer
./build-md4c-bundled-check/text_alignment_viewer
./build-md4c-bundled-check/markdown_viewer
./build-md4c-bundled-check/loader_lifecycle_viewer
./build-md4c-bundled-check/complex_scroll_stress_viewer
./build-md4c-bundled-check/virtual_list_10m_viewer
```

`complex_scroll_stress_viewer` 是复杂 `scrollView` 压力 fixture，用于检查滚轮惯性、反向输入、边界停止、dirty repaint、retained layer 复用和滚动条交互。`virtual_list_10m_viewer` 是固定行高虚拟列表 fixture，用 10,000,000 行检查惯性滚动期间的可见 slot 复用、overscan、超大 offset 下的局部坐标渲染和滚动条拖动。fixture app 只有在 `EUI_BUILD_TEST_FIXTURES=ON` 时才会生成；如果使用 CMake GUI，需要先启用这个选项，相关 target 才会出现在工程里。

其中 `layout_regression_viewer` 覆盖 `card`、padding、`wrapContentHeight`、`fill`、overlay 背景、flex 边界和 `scrollView` 内容高度；`text_alignment_viewer` 用于检查文本垂直居中和字体基线；`markdown_viewer` 用于检查 Markdown block / inline / table / code 的显示；`loader_lifecycle_viewer` 用于检查 Loader 的 destroy-on-hide 和 keep-alive 实例状态。

输入框滚动条和 HEX 颜色可使用 `input_scrollbar_viewer` 对照验证：左侧 2,000 行编辑器显式开启滚动条，右侧保留默认关闭；按钮可以动态开关、缩短内容、恢复长文本或载入 20,000 行。检查滚轮、点击轨道、跨多帧拖动、保持焦点、中文 IME 行中间插入/取消、长文本连续输入/删除和调整窗口大小。

```sh
cmake --build build-md4c-bundled-check --config Debug --target input_scrollbar_viewer input_scrollbar color_hex input_model input_editing input_runtime_probe --parallel
ctest --test-dir build-md4c-bundled-check -C Debug -R "^(input_scrollbar|color_hex|input_model|input_editing|input_runtime_probe)$" --output-on-failure
# Windows / Visual Studio 生成器：
./build-md4c-bundled-check/Debug/input_scrollbar_viewer.exe
```

`input_scrollbar` 覆盖默认关闭、溢出显隐、DPI 拖动、重组后的持续拖动、边界、滚轮和光标跟随；`color_hex` 覆盖长短 HEX、alpha、非法输入、RGBA 兼容和 DSL 隐式转换。`input_runtime_probe` 验证实际事件分发、焦点和 IME 展示/提交/取消。`input_editing` 将 150 轮随机 UTF-8 编辑的增量排版与完整排版逐行比较，并检查未编辑段落复用 metrics，输出 2,000/20,000 行中间插入、删除及预编辑更新的耗时；性能值为本机测量，不作为跨机器的固定时间断言。需要评估实际性能时将配置改为 Release。单配置生成器的可执行文件直接位于构建目录，无 `Debug/` 子目录。

交换链及外部 GPU 图像生命周期改动需运行 `gpu_image_probe`，并在 Vulkan 配置下启用
`VK_LAYER_KHRONOS_validation`。测试覆盖 24 次尺寸切换后的真实像素、旧交换链交接、
交换链与 framebuffer 创建失败后的清理和恢复，以及 256 次纹理替换后的所有权释放。
GLFW、SDL2 两种窗口后端均需验证。

性能对照使用相同 Release 场景和固定缩放次数，串行运行修改前后版本。
分别记录进程 Private Bytes、Working Set、共享/专用 GPU 内存及句柄数，停止操作后继续采样。
CPU 时间应按实际缩放次数归一化；定时测试内完成次数不同，不能只比较平均占用率。
缓存达到容量高水位不等同于泄漏，也不能仅凭 CPU 内存稳定就认定 GPU 资源已释放。
空窗口仍持续增长时，需用 SDK 示例和关闭进程级第三方 Vulkan layer 的对照定位呈现路径，
区分框架资源生命周期与驱动/系统资源回收问题。

Vulkan shader 源变更必须同步生成头并检查：

```sh
python3 scripts/generate_vulkan_shaders.py
cmake --build build-vk --target eui_check_vulkan_shaders
```

脚本会同步 rounded rect、text、image、render cache resolve、polygon 和 Shadertoy 固定 `shadertoy.vert` shader 组；新增或修改 `core/render/vulkan/shaders/*.vert|*.frag` 时，不要漏掉对应的 `vulkan_*_shaders.h`。应用 Shadertoy fragment 由上述 helper 生成独立 SPIR-V，不嵌入核心生成头。

MinGW 交叉编译验证建议在本机或 CI 临时构建目录中完成，至少确认 `eui_neo` 静态库可编译；Windows 可执行文件仍以真机运行为准。

依赖链路改动额外验证联网 fetch：

```sh
cmake -S . -B /tmp/eui-fetch -DCMAKE_BUILD_TYPE=Release -DEUI_DEPS_MODE=fetch
cmake --build /tmp/eui-fetch --parallel
```

发布前检查源码包体积：

```sh
git archive --format=zip --output=/tmp/eui-source.zip HEAD
ls -lh /tmp/eui-source.zip
```

Shadertoy 改动必须使用两个独立构建目录，并显式开启 fixture：

```sh
cmake -S . -B build-shadertoy-gl -DEUI_RENDER_BACKEND=opengl -DEUI_BUILD_TEST_FIXTURES=ON -DEUI_DEPS_MODE=bundled
cmake --build build-shadertoy-gl --target shadertoy shadertoy_probe shadertoy_runtime_probe shadertoy_graph shadertoy_primitive
ctest --test-dir build-shadertoy-gl -R "shadertoy" --output-on-failure

cmake -S . -B build-shadertoy-vk -DEUI_RENDER_BACKEND=vulkan -DEUI_BUILD_TEST_FIXTURES=ON -DEUI_DEPS_MODE=bundled
cmake --build build-shadertoy-vk --target shadertoy shadertoy_probe shadertoy_runtime_probe shadertoy_graph shadertoy_primitive
ctest --test-dir build-shadertoy-vk -R "shadertoy" --output-on-failure
```

共享 contract probe 必须覆盖：

- 固定 RGBA32F readback、同尺寸多 Pass 和 ping-pong feedback。
- Image/Buffer/Self/None 四路 `sampler2D`，图片 linear/repeat 与
  Buffer/Self/None linear/clamp 固定策略。
- graph 尺寸下的 `iResolution`/`iMouse`、实际 2D `iChannelResolution` 和区域内
  鼠标输入/捕获语义。
- 文件和 inline source、JSON importer、自定义 uniform 与结构化错误。
- Vulkan 有效 SPIR-V、无效替换保留旧像素并持续报告错误、恢复有效产物后切换 pipeline；
  替换产物由构建期 helper 生成，probe 运行时不得启动编译器。

schema 门禁检查 `assets/shaders/shadertoy/eui-shadertoy.schema.json` 是有效 JSON、只描述
当前无版本配置契约，并与 importer、`examples/shadertoy.cpp`、README 中英文、DSL、架构、集成、
开发/发布和 Shadertoy 中英文专页同步。该检查使用现有工具或 Python 标准库，不引入大型
validator 依赖。资源复制还要确认完整 `assets` 树只生成一层
`assets/shaders/shadertoy/`，不能出现 `shaders/shaders`。

Release 前还要确认 OpenGL 配置未探测 Vulkan SDK，JSON 复用现有 yyjson，图片复用现有
decoder，`eui::neo` 未链接 glslang、shaderc 或 SPIRV-Tools，运行包不携带 Shader 编译器，
并记录变更前后 Release 静态库、最小应用和运行包字节数。完整契约见
[Shadertoy 底层图元](../guides/shadertoy.md)。

Keyboard、Video、Sound、Cubemap、Volume、动态纹理/GPU import、YUV、可配置
sampler 和每 Pass 格式/分辨率不属于当前发布范围，也不作为未完成项进入门禁。

## 命名与文档规范

- 函数、类型、变量和内部节点 ID 按职责、数据含义或行为命名，不以开发阶段、修订次数或修复状态命名。协议版本、系统 API 名称等有实际兼容语义的标识不受此限制。
- 代码注释说明设计原因、所有权、生命周期、线程与同步约束，避免重复代码语义或记录开发对话。
- API 和架构文档描述实际行为、支持范围及使用条件，不混入任务清单、交付汇报或开发阶段记录。问题追踪信息保留在提交记录、Issue 或发布日志中。
- 未支持的能力、平台限制和验证范围必须明确说明，不得通过删除限制说明来暗示支持。
- 发布审查覆盖自有源码、构建脚本、测试、示例和文档；重命名必须核对引用，文案清理不得改变代码行为或资源路径。

## 提交规范

项目提交使用带 scope 的 Conventional Commits：

```text
type(scope): subject
```

允许的 type：

- `feat`：新增功能。
- `fix`：修复问题。
- `docs`：文档改动。
- `style`：格式、空白、代码风格，不改变行为。
- `refactor`：重构，不新增功能也不修复问题。
- `perf`：性能优化。
- `test`：测试相关。
- `build`：构建系统或依赖管理。
- `ci`：CI / release workflow。
- `chore`：维护性改动。
- `revert`：回滚提交。

规则：

- 必须包含 scope，例如 `docs(readme)`、`ci(release)`、`fix(input)`。
- type 和 scope 使用小写英文。
- subject 使用简短英文祈使句，不加句号。
- 避免 `update docs`、`fix bug`、`change files` 这类模糊描述。
- 提交前用 `git log --oneline -5` 确认新提交信息符合规范。

示例：

```text
docs(readme): align dependency setup documentation
ci(release): add macos release packaging
docs(workflow): add development and review guides
fix(input): correct emoji caret positioning
feat(text): add bundled emoji rendering
chore(deps): trim bundled third-party sources
```

## Release 约定

- 推送 `v*` tag 会触发 `.github/workflows/release.yml`。
- 构建开始前创建草稿，三平台附件上传完成后统一公开；发布构建包含 plot 模块。
- 定时发布由 `.github/release-plan.json` 记录 tag 和带时区时间。命中的 tag 只构建、上传草稿，
  `publish-release.yml` 提前启动并等待目标时间，再检查同一提交的 main CI、tag 构建和六个完整附件。
  检查未通过时保留草稿。GitHub 定时触发可能延迟，提前一小时启动可减少影响，流程保证不提前公开。
- 调整定时计划时同步修改 `publish-release.yml` 的 UTC cron；`workflow_dispatch` 可手动启动等待任务，
  仅接受目标时间前 75 分钟到后 6 小时的窗口。`python scripts/publish_release.py --check`
  配合 `GH_REPO` 可只检查就绪状态，不发布。
- macOS 单独重打包可运行 `gh workflow run release.yml --ref main -f tag=vX.Y.Z`；手动入口只构建指定标签的 macOS 包，保留 Windows/Linux 附件。macOS 构建并发为 2，Windows/Linux 为 4。
- CI 构建 Windows、Linux、macOS 运行包和 SDK 包。
- 运行包读取 CMake 生成的 `eui-runtime-apps.txt`，仅打包本次启用的核心示例、应用和模块示例。模块示例须调用 `eui_neo_configure_bundled_app()`，无需在 release.yml 重复维护目标名单。
- Release assets 上传运行包和 SDK 包，不上传正文截图。
- Release 正文截图使用已提交的仓库图片或 GitHub 正文附件。
- 正式版本说明保存为 `docs/releases/vX.Y.Z.md` 并提交，供 tag 发布流程读取；该目录默认被 `.gitignore` 忽略，新版本说明需显式加入跟踪。临时草稿和素材不提交，历史版本说明不进入官网现行文档目录。

## Release 检查

发布前确认：

- `git status --short` 为空。
- `vX.Y.Z` tag 指向预期提交，版本号与顶层 `CMakeLists.txt` 的 `project(... VERSION ...)` 一致。
- 从中英文 README、集成指南和 `site/llms.txt` 复制示例，检查源码与 SDK 两种接入方式。运行 `python scripts/check_docs.py` 核对文档链接、官网目录、案例资源和 sitemap。
- Windows、Linux、macOS workflow 均通过。
- Release workflow 的 unit tests 会从非源码工作目录验证随包 Shadertoy JSON、fragment 和图片；显式 Vulkan 构建还会验证随包 SPIR-V。
- OpenGL/Vulkan 独立配置的 build、Shadertoy 示例、全部 probe/unit/fixture 和 schema/docs 检查均通过。
- 严格 bundled/offline、OpenGL 不依赖 Vulkan SDK、安装包消费方和 Vulkan 预生成 SPIR-V 路径均通过。
- `eui::neo`/运行包不链接或携带 glslang、shaderc、SPIRV-Tools 等 Shader 编译器。
- Release assets 只包含运行包和 SDK 包，完整 assets 复制没有 `shaders/shaders` 嵌套，内置 Shadertoy 不包含构建机绝对资源路径。
- GitHub 自动 Source code 包体积处于合理范围，并记录 Shadertoy 变更前后产物字节差。
- Release note 中的截图能在网页正文显示。
