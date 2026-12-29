#include "eui_neo.h"

#include <string>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const DslAppConfig config = DslAppConfig{}
        .title("EUI-NEO · 我的第一个计数器")
        .pageId("eui_demo")
        .logicalWindowSize(560, 380)
        .clearColor("#F5F7FC");
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    // 让页面保存计数。每次重新组合都能取回同一个 Signal。
    auto* count = &ui.state<eui::Signal<unsigned>>("count");
    auto theme = components::theme::light();
    theme.primary = "#4867DA";

    ui.column("root").size(screen.width, screen.height)
        .align(eui::Align::CENTER, eui::Align::CENTER).gap(18)
        .content([&] {
            ui.text("title").text("你好，EUI-NEO！").fontSize(24).color("#00113F");

            // get() 在组合时订阅变化。按钮回调写入新值后，数字会自动刷新。
            ui.text("value").text(std::to_string(count->get()))
                .fontSize(72).fontWeight(750).color(theme.primary);

            ui.row("actions").size(252, 46).gap(12).content([&] {
                components::button(ui, "add").size(120, 46).text("加 1")
                    .theme(theme)
                    .onClick([count] { count->set(count->get() + 1); });
                components::button(ui, "reset").size(120, 46).text("归零")
                    .theme(theme, false)
                    .onClick([count] { count->set(0); });
            });
        });
}

} // namespace app
