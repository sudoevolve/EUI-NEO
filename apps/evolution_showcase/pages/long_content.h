#pragma once

#include "components/stage.h"

namespace evolution {

struct LongContentPage {
    int mode = 0;
    float offset = 0;
    float markdownHeight = 0;
    float measuredWidth = -1;
    std::int64_t selected = -1;
    std::string document;

    void prepare() {
        if (!document.empty()) {
            return;
        }
        document = "# 一份真正的长文档\n\n滚动时只为视口附近的内容构建 UI。\n\n";
        for (int i = 1; i <= 400; ++i) {
            document += "## " + std::to_string(i) + ". 桌面开发笔记\n\n";
            document += "**EUI-NEO** 将声明式布局、组件、数据与渲染组合在一起。长文档保留完整源内容，视口裁剪构建规模。\n\n";
            document += "- 稳定的元素标识\n- 可控的滚动位置\n- 字形度量缓存与按需图集\n\n";
            document += "> 内容很多，屏幕只需要其中一部分。\n\n";
            document += "```cpp\nmarkdown(ui, \"document\")\n    .viewport(offset, height)\n    .build();\n```\n\n";
        }
    }

    void compose(eui::Ui& ui, float width, float height) {
        prepare();
        const float aside = std::min(300.f, width * .29f);
        const float content = width - aside - 20;
        const float viewport = height - 70;
        auto style = components::MarkdownStyle(theme());
        if (measuredWidth != content || markdownHeight <= 0) {
            measuredWidth = content;
            markdownHeight = components::MarkdownBuilder::estimateHeight(document, content - 40, style);
        }
        const float total = mode == 0 ? markdownHeight : 1000000.f * 42.f;

        ui.row("long.columns")
            .size(width, height)
            .gap(20)
            .content([&] {
                ui.column("long.reader")
                    .size(content, height)
                    .gap(16)
                    .content([&] {
                        components::segmented(ui, "long.mode")
                            .size(content, 44)
                            .theme(theme())
                            .items({"400 节 Markdown", "1,000,000 条记录"})
                            .selected(mode)
                            .onChange([this](int value) {
                                mode = value;
                                offset = 0;
                            })
                            .build();

                        if (mode == 0) {
                            components::scrollView(ui, "long.markdown.scroll")
                                .size(content, viewport)
                                .theme(theme())
                                .contentHeight(markdownHeight)
                                .composeOnScrollOffsetChange()
                                .offset(offset)
                                .onChange([this](float value) {
                                    offset = value;
                                })
                                .content([&](eui::Ui& ui, float, float) {
                                    ui.stack("long.document.frame")
                                        .size(content - 18, markdownHeight)
                                        .content([&] {
                                            components::markdown(ui, "long.document")
                                                .width(content - 40)
                                                .style(style)
                                                .markdown(document)
                                                .viewport(offset, viewport, 140)
                                                .build();
                                        })
                                        .build();
                                })
                                .build();
                        } else {
                            components::virtualList(ui, "long.records")
                                .size(content, viewport)
                                .theme(theme())
                                .itemCount(1000000)
                                .rowHeight(42)
                                .offset(offset)
                                .overscanViewports(.7f)
                                .onChange([this](float value) {
                                    offset = value;
                                })
                                .row([this](eui::Ui& rowUi, const std::string& id, std::int64_t index, float w, float h) {
                                    const auto tokens = theme();
                                    const bool active = index == selected;
                                    const auto selection = core::mixColor(tokens.surface, tokens.primary, tokens.dark ? .34f : .14f);
                                    const auto normal = active ? selection : index % 2 ? tokens.surface : tokens.background;
                                    const auto hover = active ? core::mixColor(selection, tokens.primary, .12f) : tokens.surfaceHover;
                                    const auto pressed = active ? core::mixColor(selection, tokens.primary, .24f) : tokens.surfaceActive;

                                    rowUi.stack(id)
                                        .size(w, h)
                                        .content([&] {
                                            rowUi.rect(id + ".bg")
                                                .fill()
                                                .states(normal, hover, pressed)
                                                .onClick([this, index] {
                                                    selected = index;
                                                })
                                                .build();
                                            rowUi.text(id + ".text")
                                                .position(14, 0)
                                                .size(w - 28, h)
                                                .text("#" + std::to_string(index) + "     ACQUISITION / Channel " + std::to_string(index % 32) + "     ✓ Ready")
                                                .fontSize(16)
                                                .color(theme().text)
                                                .verticalAlign(eui::VerticalAlign::Center)
                                                .maxLines(1)
                                                .overflow(eui::overflow::Ellipsis)
                                                .build();
                                        })
                                        .build();
                                })
                                .build();
                        }
                    })
                    .build();

                panel(ui, "long.inspector", aside, height, [&] {
                    badge(ui, "long.badge", "VIEWPORT FIRST", aside - 44);
                    metric(ui, "long.count", mode == 0 ? "400" : "1,000,000", mode == 0 ? "完整文档章节数" : "逻辑记录总数", aside - 44);
                    text(ui, "long.offset", "Offset  " + number(offset, 0), aside - 44, 32, 16, theme().text);
                    text(ui, "long.selection", "选择  " + (selected < 0 ? std::string("—") : std::to_string(selected)), aside - 44, 30, 15, muted());
                    button(ui, "long.top", "回到顶部", aside - 44, [this] {
                        offset = 0;
                    });
                    button(ui, "long.middle", "跳到中部", aside - 44, [this, total, viewport] {
                        offset = std::max(0.f, (total - viewport) * .5f);
                    }, true);
                    button(ui, "long.bottom", "跳到末尾", aside - 44, [this, total, viewport] {
                        offset = std::max(0.f, total - viewport);
                    });
                    paragraph(ui, "long.explanation", "记录数量不等于 UI 节点数量。列表复用可见槽位，长文档只构建可见区域及邻近内容。",
                              aside - 44, 108, 16, muted());
                    code(ui, "long.code", mode == 0 ? ".viewport(offset, height)" : ".itemCount(1000000)\n.rowHeight(42)", aside - 44, 82);
                });
            })
            .build();
    }
};

} // namespace evolution
