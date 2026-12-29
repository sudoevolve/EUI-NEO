# 文档

从[集成指南](guides/integration.md)接入当前源码。下载 SDK、运行包或查看升级说明，请打开[最新发布页](https://github.com/sudoevolve/EUI-NEO/releases/latest)。

- [计数器源码](../examples/eui_demo.cpp)展示应用入口和状态更新。[官网案例](https://sudoevolve.github.io/EUI-NEO/#cases)提供实机截图、完整 C++ 源码和构建命令。
- [llms.txt](../site/llms.txt) 汇总公共 API 和用法。按设计稿实现页面可参考 [UI 复刻 Skill](skills/eui-neo-ui-replicator/SKILL.md)，移植自定义控件可参考 [Workshop 指南](../components/workshop/SKILL.md)。

## 入门接入

| 文档 | 内容 |
| --- | --- |
| [集成指南](guides/integration.md) | AtomGit、FetchContent、SDK、Linux 依赖、后端选择 |

## 基础开发

| 文档 | 内容 |
| --- | --- |
| [DSL 与界面声明](guides/dsl.md) | 应用入口、窗口配置、compose、图元和构建器 |
| [布局](guides/layout.md) | Row、Column、Stack、Flow、尺寸、F12 布局检查器 |
| [状态模型](guides/state.md) | ui.state、Signal 订阅、绑定、reactiveContent 局部重组 |
| [事件](guides/events.md) | 键盘、指针、文本、IME、手势与文件拖放 |
| [动画](guides/animation.md) | 过渡、缓动、变换 |

## 控件与数据

| 文档 | 内容 |
| --- | --- |
| [组件](guides/components.md) | 自动构建、Gallery 源码复制、虚拟列表与瀑布流、表格和图表 |
| [桌面表单与菜单](guides/desktop-ui.md) | 逻辑尺寸、表单绑定类型、下拉框、滑块、表格选择和菜单 |
| [键盘与控件语义](guides/keyboard-accessibility.md) | Tab 导航、焦点、弹层、语义快照 |
| [Markdown 视口](guides/markdown-viewport.md) | 只构建可见文本及缓存边界 |
| [UI 设计技能](skills/eui-neo-ui-replicator/SKILL.md) | 生成与复刻界面的布局、主题和组件约定 |

## 媒体与渲染

| 文档 | 内容 |
| --- | --- |
| [图片](guides/images.md) | 图片、SVG、GIF、缓存 |
| [动态纹理](guides/dynamic-textures.md) | 图像流、视频像素格式、GPU 图像 |
| [音频](guides/audio.md) | 播放器、资源和同步 |
| [Shadertoy](guides/shadertoy.md) | Pass graph、uniform、双后端契约 |

## 服务与扩展

| 文档 | 内容 |
| --- | --- |
| [异步任务](guides/async.md) | runOnce、restart、协作取消和 UI 线程回调 |
| [网络](guides/network.md) | 文本与图片请求、结果缓存和重复请求 |
| [平台能力](guides/platform.md) | 子窗口、共享状态、文件对话框、目录选择和托盘 |
| [Linux IME](platform/linux-ime-cursor.md) | X11 候选框定位与验证方法 |
| [可选模块](guides/modules.md) | 键盘、串口、科学绘图和视频示例的构建与接入 |

## 架构与维护

- [渲染架构](architecture/rendering.md)说明窗口更新、局部重组、脏区和 GPU 后端的分工。
- [保留层缓存](architecture/retained-layers.md)：缓存生命周期、资源和限制。
- [开发与发布](development/build-and-release.md)：构建、测试、SDK、发布流程。
- [贡献规范](https://github.com/sudoevolve/EUI-NEO/blob/main/CONTRIBUTING.md)。

## 目录与命名约定

`docs/` 维护面向使用者和贡献者的现行说明，以及不进入官网目录的仓库维护记录。实施计划、历史审查、测试验收和性能原始数据放在 [`docs/internal/`](internal/)。

- `guides/`：使用方法与 API 契约。
- `architecture/`：现行架构与设计边界。
- `development/`：开发、构建和发布流程。
- `platform/`：特定平台的接入与排查。
- `assets/images/`：文档截图。
- `skills/`：可分发的技能说明，保留工具要求的 `SKILL.md` 文件名。
- `releases/`：历史版本说明，供发布流程使用；官网现行文档目录不收录，发布入口为 GitHub Releases。

文件名统一使用小写英文 `kebab-case.md`，目录索引使用 `README.md`。历史记录使用 `YYYY-MM-DD-topic.md`；未实现方案只放 `docs/internal/plans/`，不得写成正式功能介绍。`docs/internal/` 不参与官网目录和 sitemap。移动文档时必须同步 README、相互引用、网站目录、`llms.txt` 和 sitemap。
