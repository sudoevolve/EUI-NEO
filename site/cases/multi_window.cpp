#include "eui_neo.h"
#include <algorithm>
#include <string>

namespace app {

// 状态属于应用，不随单个预览窗口的关闭而释放。
eui::Signal<std::string> headline{"山海之间"};
eui::Signal<float> pointSize{40};
eui::Signal<bool> night{true};

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("海报编辑器").pageId("multi_window")
        .logicalWindowSize(760, 480).clearColor("#F5F7FC");
    return config;
}

// 预览窗口在组合时订阅同一组 Signal，无需轮询或手动传递更新。
void preview(eui::Ui& ui, const eui::Screen& screen) {
    const bool dark = night.get();
    const auto& text = headline.get();
    const float w = std::max(1.f, screen.width - 64);
    const float mid = screen.height / 2;
    ui.rect("paper").size(screen.width, screen.height).color(dark ? "#00113F" : "#FDF5E6");
    ui.text("series").position(32, 26).text("FIELD NOTES    /    VOL. 01")
        .fontSize(13).fontWeight(700).color(dark ? "#A9C6FF" : "#72552B");
    ui.rect("sun").position(screen.width - 78, 22).size(44, 44).radius(22).color("#FFBD6B");
    ui.text("headline").position(32, mid - 36).size(w, 72)
        .text(text.empty() ? "未命名" : text).overflow(eui::overflow::Ellipsis)
        .fontSize(pointSize.get()).fontWeight(750).verticalAlign(eui::VerticalAlign::Center)
        .color(dark ? "#FFFFFF" : "#00113F");
    ui.rect("line").position(32, screen.height - 50).size(w, 1).color(dark ? "#405789" : "#DBCBAF");
    ui.text("edition").position(32, screen.height - 35).text(dark ? "夜间版" : "日间版")
        .fontSize(14).color(dark ? "#C7D6FB" : "#72552B");
}

void openPreview() {
    // 非模态子窗口打开后，主窗口仍可输入。也可以打开多个预览。
    openWindow(DslWindowConfig{}.title("海报预览").pageId("poster")
        .logicalWindowSize(420, 260).modal(false), preview);
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    const float w = std::max(264.f, screen.width - 72);
    auto theme = components::theme::light();
    theme.primary = "#4867DA";
    ui.text("series").position(36, 28).text("EUI-NEO   /   04   WINDOWS")
        .fontSize(14).fontWeight(700).color("#4867DA");
    ui.text("title").position(36, 56).text("多窗口实时预览").fontSize(30).fontWeight(750).color("#00113F");
    ui.rect("card").position(36, 114).size(w, 250).color("#FFFFFF").radius(18);

    ui.text("label").position(60, 136).text("海报标题").fontSize(16).fontWeight(700).color("#00113F");
    components::input(ui, "headline").position(60, 166).size(w - 48, 46).theme(theme)
        .accessibleName("海报标题").placeholder("输入标题").bind(headline);
    ui.text("size").position(60, 239).text("字号").fontSize(16).color("#00113F");
    components::slider(ui, "font").position(124, 232).size(w - 176, 32)
        .accessibleName("字号").theme(theme).range(20, 54).step(2).bind(pointSize);
    ui.text("value").position(w - 44, 237).size(56, 28).horizontalAlign(eui::HorizontalAlign::Right)
        .text(std::to_string(int(pointSize.get()))).fontSize(19).fontWeight(700).color("#4867DA");
    ui.rect("line").position(60, 282).size(w - 48, 1).color("#EBEFFB");
    ui.text("mode").position(60, 307).text("夜间配色").fontSize(16).color("#00113F");
    components::toggleSwitch(ui, "night").position(w - 40, 301).size(52, 30)
        .theme(theme).accessibleName("夜间配色").bind(night);

    components::button(ui, "open").position(36, 390).size(160, 46).theme(theme)
        .radius(12).icon(0xF24D).text("新建预览").onClick(openPreview);
    if (w >= 480)
        ui.text("hint").position(216, 403).text("打开预览后，试试拖动字号滑块。").fontSize(15).color("#526284");
}

} // namespace app
