const copy = {
  zh: {
    "nav.home": "概览", "nav.cases": "案例", "nav.start": "快速开始", "nav.components": "组件",
    "nav.docs": "文档", "nav.rendering": "渲染",
    "hero.latest": "最新版", "hero.license": "Apache 2.0 开源",
    "hero.title": "轻量跨平台 C++17 UI 框架",
    "hero.lede": "用 CMake 接入，无需安装 Qt 或 Flutter SDK。内置表格、图表、菜单等桌面控件，开箱即用。",
    "hero.browse": "浏览案例", "gallery.source": "查看 EUI Gallery 源码",
    "gallery.day": "日间", "gallery.night": "夜间", expand: "查看原图",
    "cases.title": "实战案例", all: "全部", state: "状态与数据", desktop: "桌面交互", visual: "视觉与布局",
    more: "查看全部 10 个案例", less: "收起案例", steps: "交互行为", tips: "实现要点",
    environment: "原生应用实机截图 · Windows 10 / GLFW / OpenGL",
    source: "源码与构建", download: "下载源码", loading: "正在读取…", error: "读取失败，请重试。", retry: "重新加载",
    "start.lede": "用 CMake 的 FetchContent 接入源码。eui_neo_configure_app() 负责添加窗口入口、链接库并部署运行资源。",
    "start.prep": "需要 Git、CMake 3.14+ 和 C++17 编译器。Linux 默认构建还需 OpenGL/EGL、CURL、X11、Wayland、xkbcommon 和 GLib/GIO 开发包。",
    "start.files": "将 main.cpp 和 CMakeLists.txt 放在同一目录。首次配置从 AtomGit 拉取源码，默认使用 GLFW 和 OpenGL。",
    "start.run": "在该目录执行「构建」命令。Visual Studio 生成 build/Release/my_app.exe，Ninja 和 Make 默认将程序放在 build 目录下。",
    "start.deps": "平台依赖", "start.guide": "集成指南", build: "构建", copy: "复制", copied: "已复制", failed: "请手动复制",
    "component.ref": "组件指南", controls: "输入与选择", data: "布局与数据", overlays: "菜单与弹层", style: "样式与交互",
    clock: "TimeSpot · 世界时钟", "clock.source": "查看源码",
    search: "搜索文档或 API", empty: "没有匹配的文档，请更换关键词或分类。",
    "rendering.title": "局部更新与渲染", "rendering.guide": "渲染架构",
    "flow.compose": "默认重组范围是页面。把 Signal 的读取放进顶层布局的 reactiveContent 回调，可将重组限制在订阅它的区域。",
    "flow.dirty": "重绘脏区时，渲染器复用符合条件的静态图层。包含动画、交互或滚动的子树不会进入这类缓存。",
    "flow.backend": "默认使用 GLFW 和 OpenGL。构建时可将窗口后端切换为 SDL2，或将渲染后端切换为 Vulkan，组件代码无需改动。",
    contributors: "贡献者", qq: "加入 QQ 群", releases: "版本发布",
    close: "关闭", light: "切换至浅色", dark: "切换至深色", menu: "导航菜单", lang: "English"
  },
  en: {
    "nav.home": "Overview", "nav.cases": "Examples", "nav.start": "Quick start", "nav.components": "Components",
    "nav.docs": "Docs", "nav.rendering": "Rendering",
    "hero.latest": "Latest release", "hero.license": "Open source · Apache 2.0",
    "hero.title": "A lightweight, cross-platform C++17 UI framework",
    "hero.lede": "Add EUI-NEO to an existing CMake project without installing Qt or the Flutter SDK. Tables, charts and menus come built in.",
    "hero.browse": "Examples", "gallery.source": "View EUI Gallery source",
    "gallery.day": "Light", "gallery.night": "Dark", expand: "Enlarge screenshot",
    "cases.title": "Examples", all: "All", state: "State & data", desktop: "Desktop", visual: "Layout & style",
    more: "View all 10 examples", less: "Show fewer", steps: "Behavior", tips: "Implementation notes",
    environment: "Native app screenshots · Windows 10 / GLFW / OpenGL",
    source: "Source and build", download: "Download C++", loading: "Loading…", error: "Unable to load the file.", retry: "Try again",
    "start.lede": "FetchContent pulls in the source. eui_neo_configure_app() adds the window entry point, links the library and deploys runtime assets.",
    "start.prep": "Install Git, CMake 3.14+ and a C++17 compiler. The default Linux build needs development packages for OpenGL/EGL, CURL, X11, Wayland, xkbcommon and GLib/GIO.",
    "start.files": "Save main.cpp and CMakeLists.txt in one directory. CMake fetches the source from AtomGit on first configure. GLFW and OpenGL are the defaults.",
    "start.run": "Run both commands in Build from that directory. Launch build/Release/my_app.exe for Visual Studio builds, or my_app in the build directory for Ninja or Make.",
    "start.deps": "Dependencies", "start.guide": "Integration guide", build: "Build", copy: "Copy", copied: "Copied", failed: "Copy manually",
    "component.ref": "Component guide", controls: "Input & selection", data: "Layout & data", overlays: "Menus & overlays", style: "Style & interaction",
    clock: "TimeSpot · World clock", "clock.source": "View source",
    search: "Search docs or APIs", empty: "No matches. Try another keyword or category.",
    "rendering.title": "Local updates and rendering", "rendering.guide": "Rendering architecture",
    "flow.compose": "Signals trigger page recomposition by default. Read a signal inside a top-level layout’s reactiveContent callback to limit recomposition to subscribed regions.",
    "flow.dirty": "When repainting dirty regions, the renderer reuses cached static layers. Subtrees with animations, interactions or scrolling are excluded.",
    "flow.backend": "GLFW and OpenGL are the defaults. Switch to SDL2 for windows or Vulkan for rendering at build time without changing component code.",
    contributors: "Contributors", qq: "Join QQ", releases: "Releases",
    close: "Close", light: "Use light theme", dark: "Use dark theme", menu: "Navigation menu", lang: "中文"
  }
};

const categories = [
  { id: "getting-started", zh: "入门接入", en: "Getting Started" },
  { id: "fundamentals", zh: "基础开发", en: "Fundamentals" },
  { id: "components", zh: "控件与数据", en: "Controls and Data" },
  { id: "media", zh: "媒体与渲染", en: "Media and Rendering" },
  { id: "extensions", zh: "服务与扩展", en: "Services and Extensions" },
  { id: "architecture", zh: "架构与维护", en: "Architecture and Maintenance" }
];

const docs = [
  {
    category: "getting-started",
    href: "../docs/README.md",
    zh: { title: "文档目录", desc: "全部指南与参考。" },
    en: { title: "Documentation Index", desc: "All guides and references." },
    tags: "documentation index guide llms.txt workshop skill eui_demo 文档 目录 案例"
  },
  {
    category: "getting-started",
    href: "../docs/guides/integration.md",
    zh: {
      title: "集成指南",
      desc: "SDK、FetchContent 与 CMake 接入。"
    },
    en: {
      title: "Integration Guide",
      desc: "SDK, FetchContent, and CMake setup."
    },
    tags: "integration cmake sdk install find_package fetchcontent atomgit eui_neo_configure_app linux app quick start 快速开始 依赖"
  },
  {
    category: "fundamentals",
    href: "../docs/guides/dsl.md",
    zh: {
      title: "DSL 与界面声明",
      desc: "应用入口、compose、Builder 与图元。"
    },
    en: {
      title: "DSL and UI Composition",
      desc: "App entry, compose, builders, and primitives."
    },
    tags: "dsl ui compose builder primitive layout interaction DslAppConfig DslWindowConfig logicalWindowSize"
  },
  {
    category: "fundamentals",
    href: "../docs/guides/layout.md",
    zh: {
      title: "布局",
      desc: "布局容器、尺寸、flex 与 F12 布局检查器。"
    },
    en: {
      title: "Layout",
      desc: "Containers, sizing, flex, and the F12 layout inspector."
    },
    tags: "layout row column stack flow wrapContent flex f12 layoutInspector enableLayoutInspector 布局检查 调试器"
  },
  {
    category: "fundamentals",
    href: "../docs/guides/state.md",
    zh: {
      title: "状态模型",
      desc: "Signal 订阅、控件绑定和局部重组。"
    },
    en: {
      title: "State Model",
      desc: "Signal subscriptions, control bindings, and local recomposition."
    },
    tags: "ui.state signal controlled binding lifecycle reactiveContent bind get peek notify requestRootUpdate 局部更新 状态作用域"
  },
  {
    category: "fundamentals",
    href: "../docs/guides/events.md",
    zh: {
      title: "事件",
      desc: "键盘与指针、IME、焦点、手势和文件拖放。"
    },
    en: {
      title: "Events",
      desc: "Keys, pointers, IME, focus, gestures, and file drops."
    },
    tags: "events input ime focus mouse keyboard hover press click onGesture onFileDrop FileDropEvent 拖放 手势"
  },
  {
    category: "fundamentals",
    href: "../docs/guides/animation.md",
    zh: {
      title: "动画",
      desc: "Transition、缓动、状态动画和 transform。"
    },
    en: {
      title: "Animation",
      desc: "Transitions, easing, state animation, and transforms."
    },
    tags: "animation transition easing transform"
  },
  {
    category: "components",
    href: "../docs/guides/components.md",
    zh: {
      title: "组件",
      desc: "自动构建、Gallery 源码复制、表格和虚拟列表。"
    },
    en: {
      title: "Components",
      desc: "Automatic builds, Gallery snippets, tables, and virtual lists."
    },
    tags: "components build cancel Starter Copy C++ F12 virtualMasonry 瀑布流 button input chart picker datatable markdown tooltip context menu mouse area signal virtual sort filter resize downsample 撤销 预算 表格 虚拟 排序 筛选 列宽 曲线 降采样"
  },
  {
    category: "components",
    href: "../docs/guides/desktop-ui.md",
    zh: { title: "桌面界面", desc: "表单绑定、滑块范围、表格选择、菜单与 DPI。" },
    en: { title: "Desktop UI", desc: "Form bindings, sliders, row selection, menus, and DPI." },
    tags: "desktop form label dropdown slider datatable menubar dpi bindOpen bindSelection Signal 桌面 表单 下拉 滑块 表格 菜单"
  },
  {
    category: "components",
    href: "../docs/guides/keyboard-accessibility.md",
    zh: { title: "键盘与控件语义", desc: "Tab 导航、焦点与语义快照。" },
    en: { title: "Keyboard and Control Semantics", desc: "Tab navigation, focus, and semantic snapshots." },
    tags: "accessibility keyboard focus tab semantics 无障碍 键盘 焦点 语义"
  },
  {
    category: "components",
    href: "../docs/guides/markdown-viewport.md",
    zh: { title: "Markdown 视口", desc: "段落虚拟化与高度缓存。" },
    en: { title: "Markdown Viewport", desc: "Paragraph virtualization and height caching." },
    tags: "markdown viewport virtual document 文档 视口 虚拟化"
  },
  {
    category: "components",
    href: "../docs/skills/eui-neo-ui-replicator/SKILL.md",
    zh: { title: "UI 设计技能", desc: "从设计稿到 C++ 实现、交互和实机验证。" },
    en: { title: "UI Design Skill", desc: "From a mockup to a tested C++ interface." },
    tags: "skill design replicate UI eui-neo-ui-replicator 设计 复刻"
  },
  {
    category: "media",
    href: "../docs/guides/images.md",
    zh: {
      title: "图片",
      desc: "图片源、远程图片、SVG、GIF 和纹理缓存。"
    },
    en: {
      title: "Images",
      desc: "Image sources, remote images, SVG, GIF, and texture cache."
    },
    tags: "image svg gif texture cache remote"
  },
  {
    category: "media",
    href: "../docs/guides/dynamic-textures.md",
    zh: {
      title: "动态纹理与图像流",
      desc: "RGBA、YUV 帧提交与后端支持。"
    },
    en: {
      title: "Dynamic Textures And Image Streams",
      desc: "RGBA and YUV frame submission and backend support."
    },
    tags: "dynamic texture image stream rgba8 bgra8 nv12 i420 p010 yuv video remote desktop opengl vulkan"
  },
  {
    category: "media",
    href: "../docs/guides/audio.md",
    zh: {
      title: "音频",
      desc: "播放器、资源路径与动画同步。"
    },
    en: {
      title: "Audio",
      desc: "Playback, resource paths, and animation sync."
    },
    tags: "audio miniaudio player music beat sync position duration mp3 wav flac ogg"
  },
  {
    category: "media",
    href: "../docs/guides/shadertoy.md",
    zh: {
      title: "Shadertoy",
      desc: "Pass graph、通道、uniform 与预设。"
    },
    en: {
      title: "Shadertoy",
      desc: "Pass graphs, channels, uniforms, and presets."
    },
    tags: "shadertoy shader graph pass channel uniform opengl vulkan"
  },
  {
    category: "extensions",
    href: "../docs/guides/async.md",
    zh: {
      title: "异步",
      desc: "任务重启、协作取消与 UI 线程回调。"
    },
    en: {
      title: "Async",
      desc: "Task restarts, cancellation, and UI callbacks."
    },
    tags: "app::async runOnce restart cancel CancelToken task request runtime 后台线程"
  },
  {
    category: "extensions",
    href: "../docs/guides/network.md",
    zh: {
      title: "网络",
      desc: "异步文本请求、图片请求和网络结果缓存。"
    },
    en: {
      title: "Network",
      desc: "Async text requests, image requests, and network result cache."
    },
    tags: "network async image request curl requestText textResult consumeTextResult"
  },
  {
    category: "extensions",
    href: "../docs/guides/platform.md",
    zh: {
      title: "平台能力",
      desc: "多窗口共享状态、文件对话框、URL 和托盘。"
    },
    en: {
      title: "Platform Capabilities",
      desc: "Shared window state, file dialogs, URLs, and tray."
    },
    tags: "platform openWindow DslWindowConfig modal layoutInspector Signal 子窗口 dialog save directory folder tray trayTitle trayIcon window 保存 目录 文件 对话框"
  },
  {
    category: "extensions",
    href: "../docs/platform/linux-ime-cursor.md",
    zh: { title: "Linux IME", desc: "X11 候选框定位与排查。" },
    en: { title: "Linux IME", desc: "X11 candidate-window positioning and troubleshooting." },
    tags: "linux x11 ime xim cursor input method 输入法 候选框"
  },
  {
    category: "extensions",
    href: "../docs/guides/modules.md",
    zh: {
      title: "模块",
      desc: "键盘、串口、科学绘图与视频示例。"
    },
    en: {
      title: "Modules",
      desc: "Keyboard, serial, scientific plotting, and video examples."
    },
    tags: "modules keyboard serial plot scientific optional feature 科学 绘图"
  },
  {
    category: "architecture",
    href: "../docs/architecture/rendering.md",
    zh: {
      title: "渲染架构",
      desc: "整页与局部重组、脏区绘制和 GPU 后端。"
    },
    en: {
      title: "Rendering Architecture",
      desc: "Page and region updates, dirty rectangles, and GPU backends."
    },
    tags: "opengl vulkan glfw sdl2 backend runtime render reactiveContent dirty rect cache retained layer blur fps"
  },
  {
    category: "architecture",
    href: "../docs/architecture/retained-layers.md",
    zh: {
      title: "保留层缓存",
      desc: "离屏图层缓存、资源与限制。"
    },
    en: {
      title: "Retained Layer Cache",
      desc: "Offscreen layer caching, resources, and limits."
    },
    tags: "retained layer cache static subtree opengl vulkan framebuffer texture"
  },
  {
    category: "architecture",
    href: "../docs/development/build-and-release.md",
    zh: {
      title: "开发与发布",
      desc: "平台依赖、编译器版本、构建选项和 SDK 打包。"
    },
    en: {
      title: "Development And Release",
      desc: "Platform dependencies, compilers, build options and SDK packaging."
    },
    tags: "development release build verify"
  }
];

const $ = (selector, root = document) => root.querySelector(selector);
const $$ = (selector, root = document) => [...root.querySelectorAll(selector)];
const icon = (id) => `<svg class="icon" aria-hidden="true"><use href="#${id}"/></svg>`;
const t = (key) => copy[currentLang][key];
const reader = $("#docReader");
const readerBody = $("#readerBody");
const lightbox = $("#lightbox");
const searchInput = $("#docSearch");
let currentLang = "zh";
let activeCategory = "all";
let exampleGroup = "all";
let expanded = false;
let galleryMode = document.documentElement.dataset.theme || "light";
let pendingRead;
try {
  if (localStorage.getItem("eui-site-lang") === "en") currentLang = "en";
} catch {}

function saveSetting(name, value) {
  try { localStorage.setItem("eui-site-" + name, value); } catch {}
}

function label(button, name) {
  button.setAttribute("aria-label", name);
  button.title = name;
}

function renderTheme() {
  const dark = document.documentElement.dataset.theme === "dark";
  label($("#themeButton"), t(dark ? "light" : "dark"));
  $("#themeButton").innerHTML = icon(dark ? "sun" : "moon");
  $("#clock").src = dark ? "../docs/assets/images/example-2.jpg" : "../docs/assets/images/example-1.jpg";
  renderGallery();
}

function renderGallery() {
  const dark = galleryMode === "dark";
  const gallery = $("#gallery");
  gallery.src = dark ? "./gallery-dark.png" : "./gallery-light.png";
  gallery.alt = "EUI Gallery · " + t(dark ? "gallery.night" : "gallery.day");
  $$("[data-mode]").forEach(button => button.setAttribute("aria-pressed", button.dataset.mode === galleryMode));
}

function renderLanguage() {
  const zh = currentLang === "zh";
  document.documentElement.lang = zh ? "zh-CN" : "en";
  document.title = "EUI-NEO · " + t("hero.title");
  $$("[data-i18n]").forEach(node => { node.textContent = t(node.dataset.i18n); });
  $$("[data-label]").forEach(node => label(node, t(node.dataset.label)));
  $("#langButton span").textContent = zh ? "EN" : "中文";
  label($("#langButton"), t("lang"));
  label($("#menuButton"), t("menu"));
  label(searchInput, t("search"));
  searchInput.placeholder = t("search");
  renderTheme();
  renderCases();
  renderComponents();
  renderDocs();
  updateCopyButton($(".start-layout .code-copy"));
}

$("#langButton").onclick = () => {
  currentLang = currentLang === "zh" ? "en" : "zh";
  saveSetting("lang", currentLang);
  renderLanguage();
};
$("#themeButton").onclick = () => {
  const root = document.documentElement;
  root.dataset.theme = root.dataset.theme === "dark" ? "light" : "dark";
  galleryMode = root.dataset.theme;
  saveSetting("theme", root.dataset.theme);
  renderTheme();
};
$$("[data-mode]").forEach(button => {
  button.onclick = () => {
    galleryMode = button.dataset.mode;
    renderGallery();
  };
});
$("#expandGallery").onclick = () => enlarge($("#gallery"));

function toggleMenu(open) {
  $("#nav").classList.toggle("open", open);
  $("#menuButton").setAttribute("aria-expanded", open);
}
$("#menuButton").onclick = () => toggleMenu(!$("#nav").classList.contains("open"));
document.addEventListener("click", event => {
  if (!event.target.closest("#menuButton")) toggleMenu(false);
});
document.addEventListener("keydown", event => {
  if (event.key === "Escape" && $("#nav").classList.contains("open")) {
    toggleMenu(false);
    $("#menuButton").focus();
  }
});
const links = $$("#nav a");
const sections = links.map(link => $(link.hash));
function markSection() {
  const index = sections.reduce((last, node, i) =>
    node.getBoundingClientRect().top <= 120 ? i : last, 0);
  const current = window.innerHeight + window.scrollY >= document.documentElement.scrollHeight - 2
    ? links.at(-1) : links[index];
  if (!current.hasAttribute("aria-current")) {
    links.forEach(link => link.removeAttribute("aria-current"));
    current.setAttribute("aria-current", "location");
  }
}
window.addEventListener("scroll", markSection, { passive: true });
window.addEventListener("resize", markSection);

function enlarge(image) {
  const full = $("img", lightbox);
  full.src = image.src;
  full.alt = image.alt;
  lightbox.showModal();
}

const starter = `#include "eui_neo.h"
#include <string>

namespace app {
const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}
        .title("Counter").logicalWindowSize(480, 320)
        .clearColor("#F5F7FC");
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    auto* count = &ui.state<eui::Signal<unsigned>>("count");
    auto theme = components::theme::light();
    theme.primary = "#4867DA";
    ui.column("root").size(screen.width, screen.height)
        .align(eui::Align::CENTER, eui::Align::CENTER)
        .gap(14).content([&] {
            ui.text("value").fontSize(48).color(theme.primary)
                .text(std::to_string(count->get()));
            components::button(ui, "add").text("+1").theme(theme)
                .onClick([count] { count->set(count->peek() + 1); });
            components::button(ui, "reset").text("Reset").theme(theme, false)
                .onClick([count] { count->set(0); });
        });
}
} // namespace app`;

function cmake(source) {
  return `cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(eui_neo
  GIT_REPOSITORY https://atomgit.com/sudoevolve/EUI-NEO.git
  GIT_TAG main
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(eui_neo)

add_executable(my_app ${source})
eui_neo_configure_app(my_app)`;
}
const commands = `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel`;

function highlight(code) {
  const token = /"[^"\n]*"|\/\/[^\n]*|#[^\n]*|\b(?:void|auto|namespace|const|static|int|float|return|struct|bool|if|else|for|true|false)\b|\b\w+(?=\()/g;
  let markup = "", offset = 0;
  for (const match of code.matchAll(token)) {
    const word = match[0];
    const kind = word.startsWith('"') ? "string" : /^[#/]/.test(word) ? "comment" :
      code[match.index + word.length] === "(" ? "call" : "key";
    markup += escapeHtml(code.slice(offset, match.index));
    markup += `<span class="tok-${kind}">${escapeHtml(word)}</span>`;
    offset = match.index + word.length;
  }
  return markup + escapeHtml(code.slice(offset));
}

function updateCopyButton(button, key = "copy") {
  button.innerHTML = icon("copy") + "<span>" + t(key) + "</span>";
  label(button, t(key));
}
function setupEditor(editor, name, cpp) {
  const copyButton = $(".code-copy", editor);
  const code = $("code", editor);
  const files = { cpp, cmake: cmake(name), build: commands };
  const buttons = $$("[data-file]", editor);
  let resetTimer;
  const select = (active) => {
    buttons.forEach(button => button.setAttribute("aria-pressed", button === active));
    code.innerHTML = highlight(files[active.dataset.file]);
    code.parentElement.scrollTo(0, 0);
    updateCopyButton(copyButton);
  };
  buttons.forEach(button => { button.onclick = () => select(button); });
  copyButton.onclick = async () => {
    try {
      await copyText(code.textContent);
      updateCopyButton(copyButton, "copied");
    } catch {
      updateCopyButton(copyButton, "failed");
    }
    clearTimeout(resetTimer);
    resetTimer = setTimeout(() => updateCopyButton(copyButton), 1800);
  };
  select(buttons[0]);
}

const filters = (container, entries, active, onChange) => {
  container.replaceChildren();
  entries.forEach(([id, title, count]) => {
    const button = document.createElement("button");
    button.type = "button";
    button.textContent = title;
    if (count !== undefined) {
      const amount = document.createElement("small");
      amount.textContent = count;
      button.appendChild(amount);
    }
    button.setAttribute("aria-pressed", id === active);
    button.onclick = () => {
      onChange(id);
      $('[aria-pressed="true"]', container).focus({preventScroll: true});
    };
    container.appendChild(button);
  });
};

function renderCases() {
  filters($("#caseFilters"), ["all", "state", "desktop", "visual"].map(id => [id, t(id)]),
    exampleGroup, id => {
      if (id !== exampleGroup) expanded = false;
      exampleGroup = id;
      renderCases();
    });
  const more = $("#moreCases");
  const featured = ["signal_binding", "virtual_masonry", "dynamic_theme"];
  const ordered = [...featured.map(id => cases.find(item => item.id === id)),
    ...cases.filter(item => !featured.includes(item.id))];
  const visible = exampleGroup === "all" ? (expanded ? ordered : ordered.slice(0, 3))
    : cases.filter(item => item.group === exampleGroup);
  $("#caseList").innerHTML = visible.map(item => {
    const info = item[currentLang];
    return `<a class="case-card" href="#case/${item.id}">
      <div class="case-image"><img loading="lazy" src="./cases/${item.shots[0].file}.png" width="1140" height="720" alt=""></div>
      <div class="case-info">
        <small>${escapeHtml(item.api)}</small>
        <div><h3>${escapeHtml(info.title)}</h3>${icon("up-right")}</div>
        <p>${escapeHtml(info.desc)}</p>
      </div></a>`;
  }).join("");
  more.hidden = exampleGroup !== "all";
  more.setAttribute("aria-expanded", expanded);
  more.innerHTML = t(expanded ? "less" : "more") + icon("next");
}
$("#moreCases").onclick = () => {
  expanded = !expanded;
  renderCases();
  if (!expanded) $("#cases").scrollIntoView();
};

function renderCase(item) {
  const info = item[currentLang];
  const name = item.id + ".cpp";
  const path = "./cases/" + name;
  openPanel(info.title, item.api);
  readerBody.classList.remove("markdown-body");
  readerBody.innerHTML = `
    <p>${escapeHtml(info.desc)}</p>
    <div class="shots">${item.shots.map(shot => `
      <figure>
        <button class="shot" type="button" aria-label="${t("expand")}">
          <img src="./cases/${shot.file}.png" alt="${escapeHtml(shot[currentLang])}">
        </button>
        <figcaption>${escapeHtml(shot[currentLang])}</figcaption>
      </figure>`).join("")}
    </div>
    <p><small>${t("environment")}</small></p>
    <h3>${t("steps")}</h3><p>${escapeHtml(info.steps)}</p>
    <h3>${t("tips")}</h3>
    <ul>${info.tips.map(tip => `<li>${inlineMarkdown(tip)}</li>`).join("")}</ul>
    <div class="source-heading">
      <h3>${t("source")}</h3>
      <a href="${path}" download="${name}">${t("download")} · ${name}</a>
    </div>
    <div class="source"><p>${t("loading")}</p></div>`;
  const target = $(".source", readerBody);
  loadText(path, target, cpp => {
    const editor = $(".start-layout .editor").cloneNode(true);
    $("code", editor).removeAttribute("id");
    $('[data-file="cpp"]', editor).textContent = name;
    setupEditor(editor, name, cpp);
    target.replaceChildren(editor);
  });
}

const componentGroups = {
  controls: ["button", "checkbox", "radio", "toggleSwitch", "input", "progress", "slider", "segmented",
    "stepper", "tabs", "form", "dropdown", "datePicker", "timePicker", "colorPicker"],
  data: ["scroll", "scrollView", "virtualList", "virtualMasonry", "dataTable", "carousel",
    "lineChart", "barChart", "pieChart", "markdown"],
  overlays: ["dialog", "sidebar", "toast", "tooltip", "contextMenu", "menuBar"],
  style: ["panel", "card", "layoutDebugOverlay", "mouseArea", "workshop::heartSwitch", "workshop::tiltCard"]
};

function componentLink(name) {
  if (name === "virtualMasonry") return "#case/virtual_masonry";
  if (name === "form") return "../docs/guides/desktop-ui.md" + "#form-与标签";
  if (name === "menuBar") return "../docs/guides/desktop-ui.md" + "#menubar";
  const group = ["checkbox--radio--toggleswitch", "progress--slider", "segmented--tabs",
    "datepicker--timepicker--colorpicker", "card--layoutdebugoverlay"].find(
    names => names.split("--").includes(name.toLowerCase()));
  const heading = name.startsWith("workshop::") ? "workshop" : name === "panel" ? "基础包装" : name.toLowerCase();
  return "../docs/guides/components.md" + "#" + (group || heading);
}

function renderComponents() {
  $("#componentList").innerHTML = Object.entries(componentGroups).map(([group, names]) => `
    <div class="component-set"><h3>${t(group)}</h3>
      <div>${names.map(name => `<a href="${componentLink(name)}">${name}</a>`).join("")}</div>
    </div>`).join("");
}

function renderDocs() {
  const query = searchInput.value.trim().toLowerCase();
  const matched = docs.filter(doc => {
    const group = categories.find(category => category.id === doc.category);
    return [doc.zh.title, doc.zh.desc, doc.en.title, doc.en.desc, doc.tags, group.zh, group.en]
      .join(" ").toLowerCase().includes(query);
  });
  const groups = categories.map(group => ({
    ...group, docs: matched.filter(doc => doc.category === group.id)
  }));
  filters($("#docFilters"), [["all", t("all"), matched.length],
    ...groups.map(group => [group.id, group[currentLang], group.docs.length])],
  activeCategory, id => {
    activeCategory = id;
    renderDocs();
    if ($("#docs").getBoundingClientRect().top < 0) $("#docs").scrollIntoView();
  });
  const visible = groups.filter(group => group.docs.length && (activeCategory === "all" || activeCategory === group.id));
  $("#docsGrid").innerHTML = visible.map(group => `
    <div class="doc-group">
      <h3>${group[currentLang]}</h3>
      ${group.docs.map(doc => `<a class="doc-card" href="${doc.href}">
        <h4>${escapeHtml(doc[currentLang].title)}</h4>
        <p>${escapeHtml(doc[currentLang].desc)}</p>${icon("next")}
      </a>`).join("")}
    </div>`).join("") || `<p>${t("empty")}</p>`;
}
searchInput.addEventListener("input", renderDocs);

function openPanel(title, category) {
  $("#readerTitle").textContent = title;
  $("#readerCategory").textContent = category;
  if (!reader.open) reader.showModal();
  readerBody.scrollTop = 0;
}

async function loadText(path, target, render) {
  pendingRead?.abort();
  pendingRead = new AbortController();
  const {signal} = pendingRead;
  target.textContent = t("loading");
  try {
    const response = await fetch(path, {signal});
    if (!response.ok) throw new Error(String(response.status));
    const text = await response.text();
    if (!signal.aborted) render(text);
  } catch (error) {
    if (signal.aborted) return;
    target.innerHTML = `<p>${t("error")} <button type="button" class="inline-link">${t("retry")}</button></p>`;
    $("button", target).onclick = () => loadText(path, target, render);
  }
}

function openReader(doc, fragment) {
  openPanel(doc[currentLang].title, categoryLabel(doc.category));
  readerBody.classList.add("markdown-body");
  loadText(doc.href, readerBody, markdown => {
    readerBody.innerHTML = renderMarkdown(markdown, doc.href);
    readerBody.scrollTop = 0;
    if (fragment) {
      const id = decodeURIComponent(fragment.slice(1));
      $("#" + CSS.escape(id), readerBody)?.scrollIntoView({block: "start"});
    }
  });
}

function routeExample() {
  const item = cases.find(item => "#case/" + item.id === location.hash);
  if (item) renderCase(item);
  else if (reader.open) reader.close();
}
window.addEventListener("hashchange", routeExample);
reader.onclose = () => {
  pendingRead?.abort();
  if (location.hash.startsWith("#case/")) {
    if (history.state?.fromExampleLink) history.back();
    else history.replaceState(null, "", "#cases");
  }
};

document.addEventListener("click", event => {
  const shot = event.target.closest(".shot");
  if (shot) return enlarge($("img", shot));
  const close = event.target.closest("[data-close]");
  if (close) return close.closest("dialog").close();
  const link = event.target.closest("a[href]");
  if (!link || event.ctrlKey || event.metaKey || event.shiftKey || event.altKey || link.hasAttribute("download")) return;
  if (link.getAttribute("href").startsWith("#case/")) {
    event.preventDefault();
    history.pushState({fromExampleLink: true}, "", link.hash);
    routeExample();
    return;
  }
  const doc = findDocumentByHref(link.href);
  if (doc) {
    event.preventDefault();
    openReader(doc, link.hash);
  }
});
for (const dialog of [reader, lightbox]) {
  dialog.addEventListener("click", event => {
    if (event.target !== dialog) return;
    const rect = dialog.getBoundingClientRect();
    if (event.clientX < rect.left || event.clientX > rect.right ||
        event.clientY < rect.top || event.clientY > rect.bottom) dialog.close();
  });
}

function renderMarkdown(markdown, sourceHref) {
  const lines = markdown.replace(/\r\n/g, "\n").split("\n");
  let html = "";
  let inCode = false;
  let code = [];
  let listOpen = false;
  let inTable = false;
  const headingIds = new Map();

  const closeList = () => {
    if (listOpen) {
      html += "</ul>";
      listOpen = false;
    }
  };
  const closeTable = () => {
    if (inTable) {
      html += "</tbody></table></div>";
      inTable = false;
    }
  };

  for (let index = 0; index < lines.length; index += 1) {
    const line = lines[index];
    if (line.startsWith("```")) {
      if (inCode) {
        html += `<pre><code>${escapeHtml(code.join("\n"))}</code></pre>`;
        code = [];
        inCode = false;
      } else {
        closeList();
        closeTable();
        inCode = true;
      }
      continue;
    }
    if (inCode) {
      code.push(line);
      continue;
    }
    if (!line.trim()) {
      closeList();
      closeTable();
      continue;
    }
    if (!inTable && isMarkdownTableHeader(line, lines[index + 1] || "")) {
      closeList();
      const headers = splitMarkdownTableRow(line);
      html += "<div class=\"table-scroll\"><table><thead><tr>";
      html += headers.map((cell) => `<th>${inlineMarkdown(cell, sourceHref)}</th>`).join("");
      html += "</tr></thead><tbody>";
      inTable = true;
      index += 1;
      continue;
    }
    if (inTable && isMarkdownTableRow(line)) {
      const cells = splitMarkdownTableRow(line);
      html += "<tr>";
      html += cells.map((cell) => `<td>${inlineMarkdown(cell, sourceHref)}</td>`).join("");
      html += "</tr>";
      continue;
    }
    closeTable();
    const heading = line.match(/^(#{1,4})\s+(.+)$/);
    if (heading) {
      closeList();
      const level = heading[1].length;
      const slug = heading[2].replace(/`/g, "").toLowerCase().replace(/[^\p{L}\p{N}_ -]/gu, "").replace(/ /g, "-");
      const count = headingIds.get(slug) || 0;
      headingIds.set(slug, count + 1);
      const id = count ? `${slug}-${count}` : slug;
      html += `<h${level} id="${escapeHtml(id)}">${inlineMarkdown(heading[2], sourceHref)}</h${level}>`;
      continue;
    }
    const bullet = line.match(/^\s*[-*]\s+(.+)$/);
    if (bullet) {
      if (!listOpen) {
        html += "<ul>";
        listOpen = true;
      }
      html += `<li>${inlineMarkdown(bullet[1], sourceHref)}</li>`;
      continue;
    }
    closeList();
    html += `<p>${inlineMarkdown(line, sourceHref)}</p>`;
  }
  closeList();
  closeTable();
  return html;
}

function isMarkdownTableHeader(line, separator) {
  return isMarkdownTableRow(line) && /^\s*\|?\s*:?-{3,}:?\s*(\|\s*:?-{3,}:?\s*)+\|?\s*$/.test(separator);
}

function isMarkdownTableRow(line) {
  const trimmed = line.trim();
  return trimmed.includes("|") && trimmed.split("|").length >= 3;
}

function splitMarkdownTableRow(line) {
  let trimmed = line.trim();
  if (trimmed.startsWith("|")) {
    trimmed = trimmed.slice(1);
  }
  if (trimmed.endsWith("|")) {
    trimmed = trimmed.slice(0, -1);
  }
  return trimmed.split("|").map((cell) => cell.trim());
}

function inlineMarkdown(value, sourceHref) {
  return escapeHtml(value)
    .replace(/`([^`]+)`/g, "<code>$1</code>")
    .replace(/\*\*([^*]+)\*\*/g, "<strong>$1</strong>")
    .replace(/\[([^\]]+)\]\(([^)]+)\)/g, (_, label, href) =>
      `<a href="${escapeHtml(resolveMarkdownHref(href, sourceHref))}">${label}</a>`);
}

function resolveMarkdownHref(href, sourceHref) {
  try {
    const sourceUrl = new URL(sourceHref, window.location.href);
    const target = new URL(href, sourceUrl);
    const docsAt = sourceUrl.pathname.indexOf("/docs/");
    const basePath = sourceUrl.pathname.slice(0, docsAt + 1);
    if (!["http:", "https:", "mailto:", "file:"].includes(target.protocol)) return "#";
    if (docsAt >= 0 && target.origin === sourceUrl.origin && target.pathname.startsWith(basePath)) {
      const path = target.pathname.slice(basePath.length);
      if (!path && target.hash.startsWith("#case/")) return target.hash;
      if (!path) return target.href;
      if (path === "site/llms.txt") return new URL("./llms.txt", window.location.href).href;
      // Source examples and repository files are not part of the Pages artifact.
      if (/^docs\/(internal|releases)\//.test(path) ||
          (!path.startsWith("docs/") && !path.startsWith("assets/"))) {
        const kind = path.endsWith("/") ? "tree" : "blob";
        return `https://github.com/sudoevolve/EUI-NEO/${kind}/main/${path}${target.hash}`;
      }
    }
    return target.href;
  } catch (error) {
    return "#";
  }
}

function findDocumentByHref(href) {
  const targetUrl = new URL(href, window.location.href);
  targetUrl.hash = "";
  return docs.find((doc) =>
    new URL(doc.href, window.location.href).href === targetUrl.href);
}

function categoryLabel(value) {
  const category = categories.find((item) => item.id === value);
  return category ? category[currentLang] : value;
}

function escapeHtml(value) {
  return value.replace(/[&<>"']/g, (character) => ({
    "&": "&amp;",
    "<": "&lt;",
    ">": "&gt;",
    "\"": "&quot;",
    "'": "&#039;"
  }[character]));
}

const CONTRIBUTORS_ENDPOINT =
  "https://api.github.com/repos/sudoevolve/EUI-NEO/contributors?per_page=40&anon=false";
const CONTRIBUTORS_CACHE_KEY = "eui-site-contributors";
const CONTRIBUTORS_CACHE_TTL = 6 * 60 * 60 * 1000;

function readContributorCache() {
  try {
    const raw = localStorage.getItem(CONTRIBUTORS_CACHE_KEY);
    if (!raw) {
      return null;
    }
    const parsed = JSON.parse(raw);
    if (!parsed || !Array.isArray(parsed.list) || Date.now() - parsed.time > CONTRIBUTORS_CACHE_TTL) {
      return null;
    }
    return parsed.list;
  } catch (error) {
    return null;
  }
}

function writeContributorCache(list) {
  try {
    localStorage.setItem(CONTRIBUTORS_CACHE_KEY, JSON.stringify({ time: Date.now(), list }));
  } catch (error) {
    // Private mode or quota limits should not block rendering.
  }
}

function renderContributors(list) {
  const track = document.querySelector("#contributorTrack");
  const wrapper = document.querySelector(".footer-contributors");
  if (!track || !wrapper) {
    return;
  }
  if (!list.length) {
    wrapper.hidden = true;
    return;
  }
  const markup = list
    .filter(person => /^https:\/\/github\.com\//.test(person.url) && /^https:\/\/avatars\.githubusercontent\.com\//.test(person.avatar))
    .map(
      (person) =>
        `<a class="contributor" href="${escapeHtml(person.url)}" target="_blank" rel="noopener">` +
        `<img src="${escapeHtml(person.avatar)}" alt="" loading="lazy" width="26" height="26">` +
        `<span>${escapeHtml(person.login)}</span></a>`
    )
    .join("");
  wrapper.hidden = false;
  track.innerHTML = markup;
}

async function loadContributors() {
  const cached = readContributorCache();
  if (cached) {
    renderContributors(cached);
    return;
  }
  try {
    const response = await fetch(CONTRIBUTORS_ENDPOINT, {
      headers: { Accept: "application/vnd.github+json" }
    });
    if (!response.ok) {
      throw new Error(String(response.status));
    }
    const data = await response.json();
    const list = data
      .filter((entry) => entry && entry.login && entry.type !== "Bot")
      .map((entry) => ({ login: entry.login, avatar: `${entry.avatar_url}&s=64`, url: entry.html_url }));
    writeContributorCache(list);
    renderContributors(list);
  } catch (error) {
    $(".footer-contributors").hidden = true;
  }
}

async function copyText(value) {
  if (navigator.clipboard && window.isSecureContext) {
    await navigator.clipboard.writeText(value);
    return;
  }
  const textarea = document.createElement("textarea");
  textarea.value = value;
  textarea.setAttribute("readonly", "");
  textarea.style.position = "fixed";
  textarea.style.opacity = "0";
  (reader.open ? reader : document.body).appendChild(textarea);
  textarea.select();
  const copied = document.execCommand("copy");
  textarea.remove();
  if (!copied) {
    throw new Error("Clipboard unavailable");
  }
}


setupEditor($(".start-layout .editor"), "main.cpp", starter);
renderLanguage();
routeExample();
markSection();
$("#footerYear").textContent = new Date().getFullYear();
loadContributors();
