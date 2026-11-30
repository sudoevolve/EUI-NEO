const copy = {
  zh: {
    "nav.docs": "文档",
    "nav.rendering": "渲染",
    "nav.components": "组件",
    "nav.start": "开始",
    "hero.eyebrow": "C++17 · OpenGL / Vulkan · GLFW / SDL2",
    "hero.title": "EUI-NEO",
    "hero.lede": "跨平台 C++17 UI 框架。",
    "hero.start": "开始接入",
    "hero.github": "GitHub",
    "hero.qq": "加入 QQ 群",
    "hero.scroll": "开始接入",
    "stats.window": "窗口后端",
    "stats.render": "渲染后端",
    "stats.components": "组件",
    "why.title": "功能",
    "why.performance.title": "按需渲染",
    "why.performance.text": "空闲时等待事件，脏区与图层缓存减少重绘。",
    "why.backends.title": "后端可选",
    "why.backends.text": "窗口与渲染后端可独立选择。",
    "why.cpp.title": "C++ 直写",
    "why.cpp.text": "用 C++ 声明界面和状态。",
    "why.components.title": "数据与交互",
    "why.components.text": "表格排序与筛选、曲线降采样、键盘导航。",
    "docs.title": "文档",
    "docs.lede": "文档对应当前源码，发布版本见 Releases。",
    "docs.searchLabel": "搜索",
    "docs.searchPlaceholder": "标题或关键词",
    "docs.empty": "没有匹配的文档。",
    "docs.count": "篇",
    "reader.loading": "正在读取文档...",
    "reader.error": "文档加载失败，请重试。",
    "rendering.title": "渲染",
    "flow.compose.title": "Compose",
    "flow.compose.text": "构建 UI 树，计算布局并派发交互。",
    "flow.dirty.title": "Dirty Rect",
    "flow.dirty.text": "合并变化区域，重绘受影响的内容。",
    "flow.backend.title": "Backend",
    "flow.backend.text": "OpenGL / Vulkan 管理 GPU 资源与绘制。",
    "components.title": "组件",
    "start.title": "快速开始",
    "start.cmake": "CMakeLists.txt",
    "start.app": "main.cpp",
    "start.build": "bash",
    "start.copy": "复制",
    "start.copied": "已复制",
    "start.copyFailed": "复制失败",
    "start.guide": "集成指南",
    "filter.all": "全部",
    "footer.contributors": "贡献者",
    "footer.rights": " · Apache License 2.0"
  },
  en: {
    "nav.docs": "Docs",
    "nav.rendering": "Rendering",
    "nav.components": "Components",
    "nav.start": "Start",
    "hero.eyebrow": "C++17 · OpenGL / Vulkan · GLFW / SDL2",
    "hero.title": "EUI-NEO",
    "hero.lede": "A cross-platform C++17 UI framework.",
    "hero.start": "Get Started",
    "hero.github": "GitHub",
    "hero.qq": "Join QQ Group",
    "hero.scroll": "Get Started",
    "stats.window": "window backends",
    "stats.render": "render backends",
    "stats.components": "components",
    "why.title": "Features",
    "why.performance.title": "On-demand rendering",
    "why.performance.text": "Wait for events when idle; dirty regions and layer caches reduce redraws.",
    "why.backends.title": "Backend choice",
    "why.backends.text": "Choose window and render backends independently.",
    "why.cpp.title": "Native C++",
    "why.cpp.text": "Declare UI and state in C++.",
    "why.components.title": "Data and interaction",
    "why.components.text": "Table sorting and filtering, chart downsampling, and keyboard navigation.",
    "docs.title": "Docs",
    "docs.lede": "Docs follow current source; see Releases for published versions.",
    "docs.searchLabel": "Search",
    "docs.searchPlaceholder": "Title or keyword",
    "docs.empty": "No matching documents.",
    "docs.count": "guides",
    "reader.loading": "Loading document...",
    "reader.error": "Could not load this document. Please retry.",
    "rendering.title": "Rendering",
    "flow.compose.title": "Compose",
    "flow.compose.text": "Build the UI tree, compute layout, and dispatch interactions.",
    "flow.dirty.title": "Dirty Rect",
    "flow.dirty.text": "Merge changed regions and repaint affected content.",
    "flow.backend.title": "Backend",
    "flow.backend.text": "OpenGL / Vulkan manage GPU resources and drawing.",
    "components.title": "Components",
    "start.title": "Quick Start",
    "start.cmake": "CMakeLists.txt",
    "start.app": "main.cpp",
    "start.build": "bash",
    "start.copy": "Copy",
    "start.copied": "Copied",
    "start.copyFailed": "Copy failed",
    "start.guide": "Integration Guide",
    "filter.all": "All",
    "footer.contributors": "Contributors",
    "footer.rights": " · Apache License 2.0"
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
    tags: "documentation index guide 文档 目录"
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
    tags: "integration cmake sdk install find_package fetchcontent app quick start"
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
    tags: "dsl ui compose builder primitive layout interaction"
  },
  {
    category: "fundamentals",
    href: "../docs/guides/layout.md",
    zh: {
      title: "布局",
      desc: "Row、Column、Stack、wrapContent 和 flex 行为。"
    },
    en: {
      title: "Layout",
      desc: "Row, Column, Stack, wrapContent, and flex behavior."
    },
    tags: "layout row column stack flex"
  },
  {
    category: "fundamentals",
    href: "../docs/guides/state.md",
    zh: {
      title: "状态模型",
      desc: "Runtime 状态、受控组件、Signal 绑定和生命周期。"
    },
    en: {
      title: "State Model",
      desc: "Runtime state, controlled components, Signal bindings, and lifecycle."
    },
    tags: "state signal controlled binding lifecycle"
  },
  {
    category: "fundamentals",
    href: "../docs/guides/events.md",
    zh: {
      title: "事件",
      desc: "输入队列、hover/press/click、文本输入和焦点。"
    },
    en: {
      title: "Events",
      desc: "Input queues, hover/press/click, text input, and focus."
    },
    tags: "events input ime focus mouse keyboard"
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
      desc: "输入、表格、图表与交互控件。"
    },
    en: {
      title: "Components",
      desc: "Inputs, tables, charts, and controls."
    },
    tags: "components button input chart picker datatable markdown tooltip context menu mouse area signal virtual sort filter resize downsample 撤销 预算 表格 虚拟 排序 筛选 列宽 曲线 降采样"
  },
  {
    category: "components",
    href: "../docs/guides/desktop-ui.md",
    zh: { title: "桌面界面", desc: "表单、下拉框、滑块、菜单与 DPI。" },
    en: { title: "Desktop UI", desc: "Forms, dropdowns, sliders, menus, and DPI." },
    tags: "desktop form label dropdown slider datatable menubar dpi 桌面 表单 下拉 滑块 表格 菜单"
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
    zh: { title: "UI 设计技能", desc: "界面生成与复刻规范。" },
    en: { title: "UI Design Skill", desc: "UI generation and replication rules." },
    tags: "skill design replicate UI 设计 复刻"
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
      desc: "异步任务、请求和 Runtime 结果回收。"
    },
    en: {
      title: "Async",
      desc: "Async tasks, requests, and Runtime result collection."
    },
    tags: "async task request runtime"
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
    tags: "network async image request curl"
  },
  {
    category: "extensions",
    href: "../docs/guides/platform.md",
    zh: {
      title: "平台能力",
      desc: "文件对话框、目录、URL、托盘与窗口。"
    },
    en: {
      title: "Platform Capabilities",
      desc: "File dialogs, directories, URLs, tray, and windows."
    },
    tags: "platform dialog save directory folder tray clipboard window 保存 目录 文件 对话框"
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
      desc: "Runtime、窗口与 GPU 后端边界。"
    },
    en: {
      title: "Rendering Architecture",
      desc: "Runtime, window, and GPU backend boundaries."
    },
    tags: "opengl vulkan glfw sdl2 backend runtime render dirty rect cache retained layer blur fps"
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
      desc: "构建、验证、release 和项目维护流程。"
    },
    en: {
      title: "Development And Release",
      desc: "Builds, verification, releases, and maintenance workflow."
    },
    tags: "development release build verify"
  }
];

const components = [
  "button",
  "checkbox",
  "radio",
  "toggleSwitch",
  "progress",
  "slider",
  "input",
  "segmented",
  "stepper",
  "tabs",
  "scroll",
  "scrollView",
  "markdown",
  "dropdown",
  "datePicker",
  "timePicker",
  "colorPicker",
  "dataTable",
  "dialog",
  "sidebar",
  "toast",
  "tooltip",
  "contextMenu",
  "carousel",
  "lineChart",
  "barChart",
  "pieChart",
  "mouseArea",
  "panel",
  "card",
  "layoutDebugOverlay",
  "workshop::heartSwitch",
  "workshop::tiltCard"
];

let currentLang = localStorage.getItem("eui-site-lang") || "zh";
let currentTheme = localStorage.getItem("eui-site-theme") || "dark";
let activeCategory = "all";

const searchInput = document.querySelector("#docSearch");
const filters = document.querySelector("#docFilters");
const docsGrid = document.querySelector("#docsGrid");
const reader = document.querySelector("#docReader");
const readerTitle = document.querySelector("#readerTitle");
const readerCategory = document.querySelector("#readerCategory");
const readerBody = document.querySelector("#readerBody");
const themeButton = document.querySelector("#themeButton");
const progressBar = document.querySelector("#progressBar");
const stageSections = Array.from(document.querySelectorAll("main > section"));
let tickingScroll = false;

function t(key) {
  return copy[currentLang][key] || copy.zh[key] || key;
}

function setLanguage(lang) {
  currentLang = lang;
  localStorage.setItem("eui-site-lang", lang);
  document.documentElement.lang = lang === "zh" ? "zh-CN" : "en";
  document.querySelectorAll("[data-i18n]").forEach((node) => {
    node.textContent = t(node.dataset.i18n);
  });
  document.querySelectorAll("[data-i18n-placeholder]").forEach((node) => {
    node.placeholder = t(node.dataset.i18nPlaceholder);
  });
  document.querySelectorAll(".lang-button").forEach((button) => {
    button.classList.toggle("active", button.dataset.lang === lang);
  });
  renderFilters();
  renderDocs();
}

function setTheme(theme) {
  currentTheme = theme;
  document.documentElement.dataset.theme = theme;
  localStorage.setItem("eui-site-theme", theme);
  themeButton.textContent = theme === "dark" ? "☼" : "◐";
}

function renderFilters() {
  filters.innerHTML = "";
  const choices = [{ id: "all", zh: copy.zh["filter.all"], en: copy.en["filter.all"] }, ...categories];
  choices.forEach((category) => {
    const button = document.createElement("button");
    button.type = "button";
    button.className = "filter-button";
    button.textContent = category[currentLang];
    const value = category.id;
    button.classList.toggle("active", value === activeCategory);
    button.setAttribute("aria-pressed", String(value === activeCategory));
    button.addEventListener("click", () => {
      activeCategory = value;
      renderFilters();
      renderDocs();
    });
    filters.appendChild(button);
  });
}

function docMatches(doc, query) {
  if (activeCategory !== "all" && doc.category !== activeCategory) {
    return false;
  }
  if (!query) {
    return true;
  }
  const category = categories.find((item) => item.id === doc.category);
  const haystack = `${doc.zh.title} ${doc.zh.desc} ${doc.en.title} ${doc.en.desc} ${doc.tags} ${category.zh} ${category.en}`.toLowerCase();
  return haystack.includes(query);
}

function renderDocs() {
  const query = searchInput.value.trim().toLowerCase();
  const matched = docs.filter((doc) => docMatches(doc, query));
  docsGrid.innerHTML = "";
  if (!matched.length) {
    const empty = document.createElement("div");
    empty.className = "empty-state";
    empty.textContent = t("docs.empty");
    docsGrid.appendChild(empty);
    return;
  }
  categories.forEach((category) => {
    const groupDocs = matched.filter((doc) => doc.category === category.id);
    if (!groupDocs.length) return;
    const group = document.createElement("div");
    group.className = "doc-group";
    group.setAttribute("role", "group");
    group.setAttribute("aria-labelledby", `doc-group-${category.id}`);
    group.innerHTML = `
      <div class="doc-group-heading">
        <h3 id="doc-group-${category.id}">${category[currentLang]}</h3>
        <span class="doc-group-count">${groupDocs.length} ${t("docs.count")}</span>
      </div>
    `;
    groupDocs.forEach((doc) => {
      const index = docs.indexOf(doc);
      const localized = doc[currentLang];
      const card = document.createElement("a");
      card.className = "doc-card";
      card.href = doc.href;
      card.addEventListener("click", (event) => {
        event.preventDefault();
        openReader(doc);
      });
      card.innerHTML = `
        <span class="doc-number">${String(index + 1).padStart(2, "0")}</span>
        <div class="doc-copy">
          <h4>${escapeHtml(localized.title)}</h4>
          <p>${escapeHtml(localized.desc)}</p>
        </div>
        <span class="doc-arrow" aria-hidden="true">›</span>
      `;
      group.appendChild(card);
      observeReveal(card, "doc", index);
    });
    docsGrid.appendChild(group);
  });
}

async function openReader(doc, fragment = "") {
  const localized = doc[currentLang];
  readerTitle.textContent = localized.title;
  readerCategory.textContent = categoryLabel(doc.category);
  readerBody.innerHTML = `<p>${escapeHtml(t("reader.loading"))}</p>`;
  reader.classList.add("open");
  reader.setAttribute("aria-hidden", "false");
  document.body.classList.add("reader-open");
  try {
    const response = await fetch(doc.href);
    if (!response.ok) {
      throw new Error(`HTTP ${response.status}`);
    }
    const markdown = await response.text();
    const content = doc.section
      ? extractMarkdownSection(markdown, doc.section)
      : markdown;
    readerBody.innerHTML = renderMarkdown(content, doc.href);
    readerBody.scrollTop = 0;
    if (fragment) {
      const heading = readerBody.querySelector(`[id="${CSS.escape(decodeURIComponent(fragment.slice(1)))}"]`);
      if (heading) heading.scrollIntoView({ block: "start" });
    }
  } catch (error) {
    readerBody.innerHTML = `<p>${escapeHtml(t("reader.error"))}</p>`;
  }
}

function extractMarkdownSection(markdown, heading) {
  const lines = markdown.replace(/\r\n/g, "\n").split("\n");
  const start = lines.findIndex((line) => line.trim() === `## ${heading}`);
  if (start < 0) {
    return markdown;
  }
  const end = lines.findIndex((line, index) =>
    index > start && /^##\s+/.test(line)
  );
  return lines.slice(start, end < 0 ? undefined : end).join("\n");
}

function closeReader() {
  reader.classList.remove("open");
  reader.setAttribute("aria-hidden", "true");
  document.body.classList.remove("reader-open");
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
    if (docsAt >= 0 && target.origin === sourceUrl.origin && target.pathname.startsWith(basePath)) {
      const path = target.pathname.slice(basePath.length);
      // Source examples and repository files are not part of the Pages artifact.
      if (!path.startsWith("docs/") && !path.startsWith("assets/")) {
        return `https://github.com/sudoevolve/EUI-NEO/blob/main/${path}${target.hash}`;
      }
    }
    return target.href;
  } catch (error) {
    return href;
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

function renderComponents() {
  const list = document.querySelector("#componentList");
  list.innerHTML = "";
  components.forEach((name, index) => {
    const item = document.createElement("span");
    item.className = "component-pill";
    item.textContent = name;
    list.appendChild(item);
    observeReveal(item, "component", index);
  });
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
    wrapper.classList.add("is-empty");
    return;
  }
  const markup = list
    .map(
      (person) =>
        `<a class="contributor" href="${person.url}" target="_blank" rel="noopener">` +
        `<img src="${person.avatar}" alt="" loading="lazy" width="26" height="26">` +
        `<span>${escapeHtml(person.login)}</span></a>`
    )
    .join("");
  // Duplicate the list once so the marquee loop has no visible seam.
  track.innerHTML = markup + markup;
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
    document.querySelector(".footer-contributors")?.classList.add("is-empty");
  }
}

document.querySelectorAll(".lang-button").forEach((button) => {
  button.addEventListener("click", () => setLanguage(button.dataset.lang));
});

themeButton.addEventListener("click", () => {
  setTheme(currentTheme === "dark" ? "light" : "dark");
});

document.querySelectorAll(".start-links a").forEach((link) => {
  link.addEventListener("click", (event) => {
    const doc = findDocumentByHref(link.href);
    if (!doc) {
      return;
    }
    event.preventDefault();
    openReader(doc, new URL(link.href).hash);
  });
});

document.querySelectorAll(".code-copy").forEach((button) => {
  button.addEventListener("click", async () => {
    const code = button.parentElement.querySelector("code");
    if (!code) {
      return;
    }
    try {
      await copyText(code.textContent);
      button.textContent = t("start.copied");
      window.setTimeout(() => {
        button.textContent = t("start.copy");
      }, 1400);
    } catch (error) {
      button.textContent = t("start.copyFailed");
      window.setTimeout(() => {
        button.textContent = t("start.copy");
      }, 1800);
    }
  });
});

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
  document.body.appendChild(textarea);
  textarea.select();
  const copied = document.execCommand("copy");
  textarea.remove();
  if (!copied) {
    throw new Error("Clipboard unavailable");
  }
}

document.querySelectorAll("[data-close-reader]").forEach((node) => {
  node.addEventListener("click", closeReader);
});

readerBody.addEventListener("click", (event) => {
  const link = event.target.closest("a");
  if (!link) {
    return;
  }
  const doc = findDocumentByHref(link.href);
  if (doc) {
    event.preventDefault();
    openReader(doc, new URL(link.href).hash);
  }
});

window.addEventListener("keydown", (event) => {
  if (event.key === "Escape") {
    closeReader();
  }
});

function updateScrollState() {
  const max = document.documentElement.scrollHeight - window.innerHeight;
  const progress = max > 0 ? window.scrollY / max : 0;
  const breath = (Math.sin(progress * Math.PI * 2.8) + 1) * 0.5;
  const activeIndex = activeStageIndex();

  progressBar.style.transform = `scaleX(${progress})`;
  document.documentElement.style.setProperty("--scroll-progress", (0.72 + progress * 0.28).toFixed(4));
  document.documentElement.style.setProperty("--breath", breath.toFixed(4));
  document.documentElement.style.setProperty("--stage", String(activeIndex));
  document.documentElement.style.setProperty("--breath-shift", `${(breath * 10).toFixed(2)}px`);
  document.documentElement.style.setProperty("--breath-shift-neg", `${(breath * -10).toFixed(2)}px`);
  document.documentElement.style.setProperty("--breath-small-up", `${(breath * -4).toFixed(2)}px`);
  document.documentElement.style.setProperty("--breath-small-down", `${(breath * 3).toFixed(2)}px`);
  document.documentElement.style.setProperty("--breath-scale", (1 + breath * 0.012).toFixed(4));
  document.documentElement.style.setProperty("--breath-grid-opacity", (0.48 + breath * 0.22).toFixed(4));
  document.documentElement.style.setProperty("--breath-glow", `${(12 + breath * 20).toFixed(2)}px`);
  document.documentElement.style.setProperty("--stage-primary-mix", `${(22 + breath * 34).toFixed(2)}%`);

  stageSections.forEach((section, index) => {
    section.classList.toggle("active-stage", index === activeIndex);
  });
  tickingScroll = false;
}

function requestScrollState() {
  if (tickingScroll) {
    return;
  }
  tickingScroll = true;
  window.requestAnimationFrame(updateScrollState);
}

function activeStageIndex() {
  const probe = window.innerHeight * 0.42;
  let bestIndex = 0;
  let bestDistance = Number.POSITIVE_INFINITY;
  stageSections.forEach((section, index) => {
    const rect = section.getBoundingClientRect();
    const distance = Math.abs(rect.top + rect.height * 0.28 - probe);
    if (distance < bestDistance) {
      bestDistance = distance;
      bestIndex = index;
    }
  });
  return bestIndex;
}

window.addEventListener("scroll", requestScrollState, { passive: true });
window.addEventListener("resize", requestScrollState, { passive: true });

window.addEventListener("pointermove", (event) => {
  const x = (event.clientX / window.innerWidth - 0.5) * 18;
  const y = (event.clientY / window.innerHeight - 0.5) * 18;
  document.documentElement.style.setProperty("--mx", `${x}px`);
  document.documentElement.style.setProperty("--my", `${y}px`);
}, { passive: true });

const revealObserver = new IntersectionObserver((entries) => {
  entries.forEach((entry) => {
    if (entry.isIntersecting) {
      entry.target.classList.add("revealed");
    }
  });
}, { threshold: 0.14 });

function revealKindForSection(node) {
  if (node.classList.contains("hero") || node.classList.contains("manifest")) {
    return "hero";
  }
  if (node.classList.contains("doc-search")) {
    return "docs";
  }
  if (node.classList.contains("rendering")) {
    return "render";
  }
  if (node.classList.contains("showcase")) {
    return "showcase";
  }
  if (node.classList.contains("components-band")) {
    return "components";
  }
  if (node.classList.contains("start")) {
    return "build";
  }
  return "hero";
}

function observeReveal(node, kind = "section", index = 0) {
  node.classList.add("reveal");
  node.style.setProperty("--reveal-index", String(Math.min(index, 18)));
  const revealKind = kind === "section" ? revealKindForSection(node) : kind;
  node.classList.add(`reveal-stage-${revealKind}`);
  revealObserver.observe(node);
}

document.querySelectorAll("main > section").forEach((node, index) => {
  observeReveal(node, "section", index);
});
document.querySelectorAll(".flow-item").forEach((node, index) => {
  observeReveal(node, "flow", index);
});
document.querySelectorAll(".start-step").forEach((node, index) => {
  observeReveal(node, "code", index);
});

document.querySelectorAll("[data-start-tab]").forEach((tab) => {
  tab.addEventListener("click", () => {
    const selected = tab.dataset.startTab;
    document.querySelectorAll("[data-start-tab]").forEach((item) => {
      const active = item === tab;
      item.classList.toggle("active", active);
      item.setAttribute("aria-selected", active ? "true" : "false");
    });
    document.querySelectorAll("[data-start-panel]").forEach((panel) => {
      const active = panel.dataset.startPanel === selected;
      panel.classList.toggle("active", active);
      panel.hidden = !active;
    });
  });
});

searchInput.addEventListener("input", renderDocs);
renderComponents();
setTheme(currentTheme);
setLanguage(currentLang);
updateScrollState();

const footerYear = document.querySelector("#footerYear");
if (footerYear) {
  footerYear.textContent = String(new Date().getFullYear());
}
loadContributors();
