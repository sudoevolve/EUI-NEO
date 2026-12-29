#include "eui_neo.h"
#include <algorithm>
#include <cstdint>
#include <string>

namespace app {
const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("EUI-NEO | 山色图集")
        .pageId("virtual_masonry").logicalWindowSize(760, 480).clearColor("#F5F7FC");
    return config;
}

// 直接用图元画风景，无需下载图片。每张卡片的子节点都以 item ID 开头。
void landscape(eui::Ui& ui, const std::string& id, std::int64_t i, float w, float h) {
    struct Palette { const char *name, *sky, *light, *far, *near; };
    static const Palette colors[] = {
        {"蓝岚", "#7AA6FF", "#EDF1FF", "#4867DA", "#163580"},
        {"落日", "#FFAD86", "#FFE9B5", "#DE765F", "#973F42"},
        {"星夜", "#574C91", "#C7B6FA", "#716AB3", "#343866"},
        {"霜林", "#88BDE9", "#ECF8FF", "#6087AF", "#27496F"},
        {"金秋", "#F7C06C", "#FEEDAD", "#DC8F3E", "#985123"},
        {"春野", "#B3D895", "#FFFAC4", "#6BA387", "#325F54"}
    };
    const auto& p = colors[i % 6];
    const float horizon = h - 43, sun = std::min(w * .24f, horizon * .33f);
    const float peak = (i % 2 ? .72f : .27f) * w;
    ui.rect(id + ".card").size(w, h).radius(15).color("#FFFFFF");
    ui.rect(id + ".sky").size(w, horizon).radius(15).gradient(p.sky, p.light);
    ui.rect(id + ".sun").position(w - peak - sun / 2, horizon * .18f)
        .size(sun, sun).radius(sun / 2).color("#FFF9DC");
    ui.polygon(id + ".ridge").size(w, horizon).color(p.far)
        .points({{0, horizon * .76f}, {peak, horizon * .31f}, {w, horizon * .84f},
                 {w, horizon}, {0, horizon}});
    ui.polygon(id + ".hill").size(w, horizon).color(p.near)
        .points({{0, horizon * .82f}, {w - peak, horizon * .57f},
                 {w, horizon * .68f}, {w, horizon}, {0, horizon}});
    ui.text(id + ".name").position(14, horizon + 10).size(std::max(1.f, w - 28), 24)
        .text(std::string(p.name) + "    /    " + std::to_string(i + 1))
        .fontSize(15).fontWeight(650).color("#00113F");
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    const float width = std::max(1.f, screen.width - 72);
    auto& offset = ui.state<eui::Signal<float>>("offset");
    ui.text("series").position(36, 28).size(width, 22)
        .text("EUI-NEO   /   08   MASONRY").fontSize(14).fontWeight(700).color("#4867DA");
    ui.text("title").position(36, 54).size(width, 42)
        .text("山色图集").fontSize(30).fontWeight(750).color("#00113F");
    if (width > 320)
        ui.text("hint").position(36, 67).size(width, 24).horizontalAlign(eui::HorizontalAlign::Right)
            .text("1,000 张作品   ·   滚轮浏览").fontSize(15).color("#526284");

    // 先估算全部位置，再为视口及上下各半屏的项目创建节点。
    components::virtualMasonry(ui, "gallery").position(36, 116)
        .size(width, std::max(1.f, screen.height - 136))
        .columns(std::max(1, int(width / 205))).gap(14)
        .theme(components::theme::light()).scrollbarGap(10)
        .itemCount(1000).bind(offset).overscanViewports(.5f)
        .itemHeight([](std::int64_t i, float w) {
            return 43 + w * (.48f + .14f * float((i * 3 + 1) % 5));
        })
        .item(landscape);
}
} // namespace app
