#pragma once

#include "components/stage.h"

namespace evolution {

inline void overview(eui::Ui& ui, float width, float height) {
    const float heroHeight = 270;
    ui.column("overview")
        .size(width, height)
        .gap(20)
        .content([&] {
            ui.stack("overview.hero")
                .size(width, heroHeight)
                .clip()
                .content([&] {
                    ui.rect("overview.gradient")
                        .fill()
                        .radius(20)
                        .gradient("#202053", "#0D3341", eui::GradientDirection::Horizontal)
                        .build();

                    for (int i = 0; i < 7; ++i) {
                        const float x = width * 0.62f + i * 24;
                        ui.rect("overview.ray." + std::to_string(i))
                            .position(x, -40 + i * 8.f)
                            .size(34, 370)
                            .radius(17)
                            .rotate(0.52f)
                            .color(i % 2 ? "#7869ED" : "#53D8E8")
                            .opacity(0.12f + i * 0.025f)
                            .build();
                    }

                    ui.column("overview.headline")
                        .position(32, 26)
                        .size(width - 64, 220)
                        .gap(10)
                        .content([&] {
                            badge(ui, "overview.label", "BUILT WITH EUI-NEO", 180);
                            text(ui, "overview.wordmark", "EVOLUTION", width - 64, 82, 68, "#FFFFFF");
                            text(ui, "overview.pitch", "轻量 UI，完整桌面体验。", width - 64, 42, 28, "#FFFFFF");
                            text(ui, "overview.range", "0.5.9 → 0.6.6    /    用交互，看见更新", width - 64, 26, 15, "#A9B5DB");
                        })
                        .build();
                })
                .build();

            ui.row("overview.numbers")
                .size(width, 82)
                .gap(24)
                .content([&] {
                    const float cell = (width - 72) / 4;
                    metric(ui, "overview.versions", "08", "版本节点", cell);
                    metric(ui, "overview.chapters", "10", "可交互主题", cell, "#A99BFF");
                    metric(ui, "overview.rows", "100,000", "真实表格记录", cell, "#FDBA74");
                    metric(ui, "overview.language", "C++17", "全部由原生 DSL 构建", cell, "#86EFAC");
                })
                .build();

            const float gap = 10;
            const float cellWidth = (width - gap * 4) / 5;
            const float cellHeight = std::max(100.f, (height - 432) * .5f);
            for (int row = 0; row < 2; ++row) {
                ui.row("overview.tiles." + std::to_string(row))
                    .size(width, cellHeight)
                    .gap(gap)
                    .content([&] {
                        for (int column = 0; column < 5; ++column) {
                            const int index = row * 5 + column + 1;
                            const auto id = "overview.jump." + std::to_string(index);
                            ui.stack(id)
                                .size(cellWidth, cellHeight)
                                .content([&] {
                                    ui.rect(id + ".bg")
                                        .fill()
                                        .radius(13)
                                        .color(theme().surface)
                                        .border(1, theme().border)
                                        .hoverColor(theme().surfaceHover)
                                        .pressedScale(.98f)
                                        .transition(motion())
                                        .onClick([index] {
                                            presenter().go(index);
                                        })
                                        .accessible(eui::AccessibleRole::Button, chapters[index].name)
                                        .focusable()
                                        .build();

                                    ui.text(id + ".icon")
                                        .position(15, 14)
                                        .size(32, 32)
                                        .icon(chapters[index].icon)
                                        .fontSize(23)
                                        .color(index % 2 ? cyan() : eui::Color("#B0A2FF"))
                                        .build();

                                    ui.text(id + ".title")
                                        .position(15, 52)
                                        .size(cellWidth - 25, 25)
                                        .text(chapters[index].name)
                                        .fontSize(16)
                                        .color(theme().text)
                                        .maxLines(1)
                                        .overflow(eui::overflow::Ellipsis)
                                        .build();

                                    ui.text(id + ".detail")
                                        .position(15, 81)
                                        .size(cellWidth - 30, std::max(30.f, cellHeight - 87))
                                        .text(chapters[index].subtitle)
                                        .fontSize(12)
                                        .lineHeight(19)
                                        .color(muted())
                                        .wrap()
                                        .maxLines(3)
                                        .overflow(eui::overflow::Ellipsis)
                                        .build();
                                })
                                .build();
                        }
                    })
                    .build();
            }
        })
        .build();
}

} // namespace evolution
