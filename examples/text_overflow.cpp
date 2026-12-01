#include "eui_neo.h"

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}
        .title("Text Overflow")
        .logicalWindowSize(860, 560)
        .clearColor({0.07f, 0.08f, 0.10f, 1.0f})
        .showDebugStatsInTitle(false);
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    static float width = 280.f;
    const std::string value = u8"EUI-NEO 文本显示：窗口缩放时保留完整原文，并按可用宽度排版。";

    ui.column("root")
        .width(screen.width)
        .height(screen.height)
        .padding(24.f)
        .gap(12.f)
        .content([&] {
            components::slider(ui, "width")
                .size(std::min(480.f, screen.width - 48.f), 32.f)
                .range(100.f, 480.f)
                .value(width)
                .onChange([](float value) {
                    width = value;
                })
                .build();

            const eui::overflow modes[] = {
                eui::overflow::Visible,
                eui::overflow::Clip,
                eui::overflow::Ellipsis,
                eui::overflow::Ellipsis
            };
            const char* labels[] = {
                "Visible",
                "Clip",
                "Ellipsis",
                "wrap + maxLines(2)"
            };

            for (int i = 0; i < 4; ++i) {
                const std::string id = "sample." + std::to_string(i);
                const float available = std::min(width, std::max(1.f, screen.width - 48.f));

                ui.text(id + ".label")
                    .text(labels[i])
                    .fontSize(14.f)
                    .color({.6f, .7f, .8f, 1.f})
                    .build();

                ui.stack(id)
                    .width(available)
                    .height(eui::SizeValue::wrapContent())
                    .content([&] {
                        ui.rect(id + ".bg")
                            .fill()
                            .color({.13f, .16f, .2f, 1.f})
                            .build();

                        ui.text(id + ".text")
                            .width(available)
                            .text(value)
                            .fontSize(20.f)
                            .lineHeight(28.f)
                            .wrap(i == 3)
                            .maxLines(i == 3 ? 2 : 1)
                            .overflow(modes[i])
                            .build();
                    })
                    .build();
            }
        })
        .build();
}

} // namespace app
