#include "eui_neo.h"
#include <algorithm>
#include <string>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("动态主题").pageId("dynamic_theme")
        .logicalWindowSize(760, 480).clearColor("#F5F7FC");
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    auto& dark = ui.state<eui::Signal<bool>>("dark");
    auto& accent = ui.state<eui::Signal<int>>("accent");
    const char* swatches[] = {"#4867DA", "#5E54BC", "#BC4836"};
    const char* hex = swatches[accent.get()];

    // 先从框架获取明暗主题，再统一覆盖强调色和页面底色。
    auto theme = dark.get() ? components::theme::dark() : components::theme::light();
    theme.primary = hex;
    theme.background = theme.dark ? "#0A1433" : "#F5F7FC";
    theme.surface = theme.dark ? "#16264D" : "#FFFFFF";
    theme.text = theme.dark ? "#F5F7FC" : "#00113F";
    theme.border = theme.dark ? "#40537E" : "#D3DDF2";
    const eui::Color muted = theme.dark ? "#BBCBF0" : "#526284";

    const float width = std::clamp(screen.width - 72, 360.f, 880.f);
    const float x = (screen.width - width) / 2;
    const float y = std::max(0.f, (screen.height - 480) / 2);
    ui.rect("background").size(screen.width, screen.height).color(theme.background);
    ui.text("series").position(x, y + 28).text("EUI-NEO   /   10   THEME")
        .fontSize(14).fontWeight(700).color(theme.dark ? "#A3BEFF" : "#4867DA");
    ui.text("title").position(x, y + 55).text("切换明暗与强调色")
        .fontSize(width < 440 ? 23 : 30).fontWeight(750).color(theme.text);
    components::toggleSwitch(ui, "mode").position(x + width - 145, y + 55).size(145, 38)
        .theme(theme).text("深色模式").fontSize(16).bind(dark);

    // 图元直接读颜色，组件通过 .theme() 共用同一套配色。
    ui.rect("card").position(x, y + 116).size(width, 330).radius(20).color(theme.surface);
    const float inner = width - 56;
    ui.rect("sample").position(x + 28, y + 144).size(inner, 118).radius(14)
        .gradient(theme.primary, eui::mixColor(theme.primary, "#00113F", .47f),
                  eui::GradientDirection::Horizontal);
    ui.text("label").position(x + 50, y + 164).text("当前强调色")
        .fontSize(15).color("#FFFFFF");
    ui.text("code").position(x + 50, y + 191).text(hex)
        .fontSize(34).fontWeight(700).color("#FFFFFF");
    ui.text("icon").position(x + width - 110, y + 171).size(64, 64)
        .icon(theme.dark ? 0xF186 : 0xF185).fontSize(48).color("#FFFFFF")
        .horizontalAlign(eui::HorizontalAlign::Center).verticalAlign(eui::VerticalAlign::Center);
    const float step = (inner + 6) / 10;
    for (int i = 0; i < 10; ++i) {
        ui.rect("tint." + std::to_string(i)).position(x + 28 + i * step, y + 277)
            .size(step - 6, 30).radius(6)
            .color(eui::mixColor(theme.surface, theme.primary, (i + 1) / 10.f));
    }
    ui.text("palette").position(x + 28, y + 333).text("选择强调色").fontSize(15).color(muted);
    components::segmented(ui, "options").position(x + 28, y + 367).size(inner, 48)
        .theme(theme).items({"钴蓝", "鸢尾紫", "陶土红"}).bind(accent);
}

} // namespace app
