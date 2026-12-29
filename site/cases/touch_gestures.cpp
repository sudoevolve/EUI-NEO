#include "eui_neo.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("双指手势").pageId("touch_gestures")
        .logicalWindowSize(760, 480).clearColor("#F5F7FC");
    return config;
}

struct Pose {
    float x = 0, y = 0, zoom = 1, degrees = -8, unitsPerPixel = 1;
    void resize(double factor) {
        zoom = std::clamp(float(zoom * factor), 0.4f, 3.f);
    }
};

// 用图元画一张明信片，整组共用一次变换。
void postcard(eui::Ui& ui) {
    ui.rect("paper").size(236, 166).color("#FFFFFF").radius(10).shadow(18, 0, 6, "#00113F33");
    ui.rect("sky").position(10, 10).size(216, 118).gradient("#8AB6FF", "#FFE9BB");
    ui.rect("sun").position(152, 25).size(49, 49).radius(25).color("#FFAE62");
    ui.polygon("ridge").position(10, 10).size(216, 118).color("#4867DA")
        .points({{0, 72}, {38, 44}, {104, 90}, {158, 52}, {216, 84}, {216, 118}, {0, 118}});
    ui.polygon("hill").position(10, 10).size(216, 118).color("#163580")
        .points({{0, 102}, {73, 57}, {145, 95}, {216, 69}, {216, 118}, {0, 118}});
    ui.text("caption").position(15, 139).text("MOUNTAIN   /   07").color("#163580").fontSize(13);
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    auto* pose = &ui.state<Pose>("pose");
    const float w = std::max(300.f, screen.width - 72), h = std::max(128.f, screen.height - 211);
    const auto pan = [pose, w, h](double dx, double dy) {
        pose->x = std::clamp(pose->x + float(dx) * pose->unitsPerPixel, -w * .44f, w * .44f);
        pose->y = std::clamp(pose->y + float(dy) * pose->unitsPerPixel, -h * .44f, h * .44f);
    };
    ui.text("series").position(36, 28).text("EUI-NEO   /   07   GESTURES")
        .fontSize(14).fontWeight(700).color("#4867DA");
    ui.text("title").position(36, 55).text("双指移动、缩放和旋转").fontSize(30).color("#00113F");
    ui.stack("canvas").position(36, 116).size(w, h).clip().content([&] {
        // 手势绑定在固定画布上，图片移走时也能继续拖动。
        ui.rect("surface").size(w, h).radius(18).color("#E3EBFF")
            .onGesture([pose, pan](const eui::GestureEvent& event) {
                if (event.phase != eui::GesturePhase::Update) return;
                pan(event.deltaX, event.deltaY);
                pose->resize(event.scale);
                pose->degrees += float(event.rotation);
            })
            .onPress([pose, w](const auto&, const eui::Rect& bounds) {
                if (bounds.width > 0) pose->unitsPerPixel = w / bounds.width;
            })
            .onDrag([pan](const auto& event) { pan(event.deltaX, event.deltaY); })
            .onScroll([pose](const auto& event) { pose->resize(std::pow(1.1, event.y)); });

        ui.stack("photo").position((w - 236) / 2, (h - 166) / 2).size(236, 166)
            .translate(pose->x, pose->y).scale(pose->zoom)
            .rotate(pose->degrees * 0.017453293f) // 手势为角度，rotate 接收弧度。
            .content([&] { postcard(ui); });
        ui.text("readout").position(20, 17).fontSize(15).color("#2B488C")
            .text(std::to_string(std::lround(pose->zoom * 100)) + "%    /    "
                + std::to_string(std::lround(pose->degrees)) + "°");
    });

    auto colors = components::theme::light();
    colors.primary = "#4867DA";
    ui.text("hint").position(36, h + 147).fontSize(16).color("#526284")
        .size(w - 228, 42).wrap().text("也可以用鼠标拖动，滚轮缩放");
    components::button(ui, "rotate").position(w - 174, h + 136).size(110, 41)
        .theme(colors, false).radius(10).text("旋转 15°").onClick([pose] { pose->degrees += 15; });
    components::button(ui, "reset").position(w - 52, h + 136).size(88, 41)
        .theme(colors).radius(10).text("复位").onClick([pose] { *pose = Pose{}; });
}

} // namespace app
