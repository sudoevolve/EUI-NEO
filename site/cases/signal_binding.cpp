#include "eui_neo.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("进度联动").pageId("signal_binding")
        .logicalWindowSize(760, 480).clearColor("#F5F7FC");
    return config;
}

struct Player {
    eui::Signal<float> percent{64.f};
};

void compose(eui::Ui& ui, const eui::Screen& screen) {
    // ui.state 在重组之间保留进度。get() 让本页订阅它的变化。
    auto* player = &ui.state<Player>("player");
    const int percent = int(player->percent.get());
    auto theme = components::theme::light();
    theme.primary = "#4867DA";
    theme.text = "#00113F";
    theme.border = "#D3DDF2";

    const float width = std::clamp(screen.width - 72, 320.f, 880.f);
    const float x = (screen.width - width) / 2;
    const float y = std::max(0.f, (screen.height - 480) / 2);
    ui.text("series").position(x, y + 28).text("EUI-NEO   /   01   SIGNAL")
        .fontSize(14).fontWeight(700).color(theme.primary);
    ui.text("title").position(x, y + 55).text("拖动滑块，波形同步")
        .fontSize(30).fontWeight(750).color(theme.text);
    ui.rect("card").position(x, y + 116).size(width, 330).radius(20).color("#FFFFFF");
    ui.text("name").position(x + 28, y + 155).text("模拟播放进度").fontSize(18).color("#526284");
    ui.text("percent").position(x + 28, y + 137).size(width - 56, 56)
        .horizontalAlign(eui::HorizontalAlign::Right).text(std::to_string(percent) + "%")
        .fontSize(40).fontWeight(700).color(theme.primary);

    // 每格对应一个百分点，只画示意波形，无需音频文件。
    const float pitch = (width - 56) / 100;
    for (int i = 0; i < 100; ++i) {
        const float h = 8 + 86 * std::abs(std::sin(i * .18f) * std::cos(i * .73f));
        ui.rect("sample." + std::to_string(i)).position(x + 28 + pitch * i, y + 249 - h / 2)
            .size(pitch * .63f, h).radius(3).color(i < percent ? "#4867DA" : "#DBE3F6");
    }

    // 拖动时 bind 写回进度。按钮也能写入同一个 Signal，让滑块反向跟随。
    components::slider(ui, "seek").position(x + 28, y + 313).size(width - 56, 34)
        .theme(theme).accessibleName("播放进度").range(0, 100).step(1).bind(player->percent);
    const float buttonWidth = (width - 80) / 3;
    for (int i = 0; i < 3; ++i) {
        const int target = 50 * i;
        components::button(ui, "jump." + std::to_string(i))
            .position(x + 28 + i * (buttonWidth + 12), y + 373).size(buttonWidth, 44)
            .theme(theme, percent == target).radius(10).fontSize(16)
            .text(i == 0 ? "回到开头" : i == 1 ? "跳到一半" : "跳到结尾")
            .onClick([player, target] { player->percent.set(float(target)); });
    }
}

} // namespace app
