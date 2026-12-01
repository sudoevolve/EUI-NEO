#pragma once

#include "components/stage.h"
#include <fstream>
#include <filesystem>

namespace evolution {

struct ReleaseSummary {
    const char* version;
    const char* title;
    const char* feature;
    int chapter;
};

inline constexpr std::array<ReleaseSummary, 8> releases{{
    {"0.5.9", "统一 CMake 与 SDK 接入", "外部项目入口、资源部署、脏区合并、背景缓存与渲染统计。", 10},
    {"0.6.0", "GPU 图像、音频与长内容", "外部纹理、onShutdown、多行滚动编辑、HEX 颜色、窗口配置和虚拟列表。", 8},
    {"0.6.1", "窗口与 Linux 输入体验", "透明 framebuffer、窗口移动缩放、onStart/appId、XIM 光标和首帧呈现修复。", 7},
    {"0.6.2", "触摸与文本性能", "单指触摸与像素滚动、Markdown 视口、字形度量缓存和按需图集上传。", 4},
    {"0.6.3", "专业桌面数据工具", "键盘与语义、虚拟表格、系统对话框、撤销预算、实时曲线、异步与串口修复。", 2},
    {"0.6.4", "交互反馈更自然", "鼠标/触摸与键盘焦点样式分离，修复 MSVC 构建警告。", 7},
    {"0.6.5", "桌面工作流与科学绘图", "Form、MenuBar、多选表格、业务 Slider、逻辑窗口、多指手势、Wayland 与完整 plot 模块。", 5},
    {"0.6.6", "文本可用性与开发体验", "密码模式、眼睛图标、overflow/maxLines、API 注释、模块示例与文档整理。", 3}
}};

struct HistoryPage {
    int selected = 7;
    int loaded = -1;
    float offset = 0;
    float measuredWidth = -1;
    float contentHeight = 0;
    bool measuredLight = false;
    std::string body;

    void compose(eui::Ui& ui, float width, float height) {
        const float side = 240;
        const float content = width - side - 20;
        auto style = components::MarkdownStyle(theme());
        if (loaded != selected) {
            loaded = selected;
            offset = 0;
            std::ifstream input(std::filesystem::u8path(resource("assets/evolution/releases/v" + std::string(releases[selected].version) + ".md")), std::ios::binary);
            body.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
            if (body.empty()) {
                body = "# 发布说明未找到\n\n请重新构建，确认应用本地 assets 已部署。";
            }
            measuredWidth = -1;
        }
        if (measuredWidth != content || measuredLight != presenter().light) {
            contentHeight = components::MarkdownBuilder::estimateHeight(body, content - 34, style);
            measuredWidth = content;
            measuredLight = presenter().light;
        }
        ui.row("history.columns")
            .size(width, height)
            .gap(20)
            .content([&] {
                panel(ui, "history.timeline", side, height, [&] {
                    text(ui, "history.label", "RELEASE TIMELINE", side - 44, 28, 12, muted());
                    for (int i = 0; i < 8; ++i) {
                        button(ui, "history.version." + std::to_string(i), releases[i].version, side - 44, [this, i] {
                            selected = i;
                        }, selected == i, 0, 44);
                    }
                    paragraph(ui, "history.boundary", "历史说明保留当时的支持范围；后续版本的实现以较新说明为准。", side - 44, 100, 13, muted());
                });
                ui.column("history.content")
                    .size(content, height)
                    .gap(14)
                    .content([&] {
                        section(ui, "history.summary", releases[selected].title, releases[selected].feature, content);
                        ui.row("history.actions")
                            .size(content, 40)
                            .gap(12)
                            .content([&] {
                                button(ui, "history.example", selected == 0 ? "查看接入代码" : "进入相关演示", 170, [this] {
                                    if (selected == 0) {
                                        body = "# CMake / SDK 接入\n\n```cmake\nfind_package(EuiNeo CONFIG REQUIRED)\nadd_executable(my_app main.cpp)\neui_neo_configure_app(my_app)\n```\n\n源码接入可使用 `add_subdirectory` 或固定版本的 FetchContent。\n\n## 公共 API 注释\n\n悬停查看参数、返回值、单位、资源生命周期和约束。\n\n## 交付\n\nWindows x64、Linux x64、macOS arm64：运行包 + SDK。\n\nGLFW / SDL2 与 OpenGL / Vulkan 分别可选；plot、keyboard、serial 通过独立模块 target 链接。\n\n透明 framebuffer、IME、原生窗口操作和触控能力取决于所选平台与后端。软件渲染器仍是计划，不作为已交付功能展示。";
                                        measuredWidth = -1;
                                        offset = 0;
                                    } else {
                                        presenter().go(releases[selected].chapter);
                                    }
                                }, true, 0xf04b);
                                button(ui, "history.release", "GitHub 发布记录", 170, [this] {
                                    eui::platform::openUrl("https://github.com/sudoevolve/EUI-NEO/releases/tag/v" + std::string(releases[selected].version));
                                }, false, 0xf08e);
                            })
                            .build();
                        components::scrollView(ui, "history.scroll")
                            .size(content, height - 150)
                            .theme(theme())
                            .contentHeight(contentHeight)
                            .composeOnScrollOffsetChange()
                            .offset(offset)
                            .onChange([this](float value) {
                                offset = value;
                            })
                            .content([&](eui::Ui& ui, float, float) {
                                ui.stack("history.document.frame")
                                    .size(content - 18, contentHeight)
                                    .content([&] {
                                        components::markdown(ui, "history.document")
                                            .width(content - 34)
                                            .style(style)
                                            .markdown(body)
                                            .viewport(offset, height - 150, 100)
                                            .build();
                                    })
                                    .build();
                            })
                            .build();
                    })
                    .build();
            })
            .build();
    }
};

} // namespace evolution
