#include "eui_neo.h"
#include <algorithm>
#include <string>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("键盘导航").pageId("keyboard_navigation")
        .logicalWindowSize(760, 480).clearColor("#F5F7FC");
    return config;
}

struct Plan {
    eui::Signal<float> minutes{25};
    eui::Signal<bool> reminder{true};
    std::string applied = "尚未应用";
};

void compose(eui::Ui& ui, const eui::Screen& screen) {
    auto* plan = &ui.state<Plan>("plan");
    auto colors = components::theme::light();
    colors.primary = "#4867DA";
    colors.text = "#00113F";
    const float width = std::clamp(screen.width - 72, 500.f, 840.f);
    const float left = (screen.width - width) / 2;
    const float split = width * 0.55f;

    ui.stack("page").position(left, std::max(0.f, (screen.height - 480) / 2)).size(width, 480).content([&] {
        ui.text("series").position(0, 28).text("EUI-NEO   /   06   KEYBOARD")
            .fontSize(14).fontWeight(700).color(colors.primary);
        ui.text("title").position(0, 55).text("用键盘设置专注计划").fontSize(30).color(colors.text);
        ui.rect("card").position(0, 116).size(width, 330).radius(20).color("#FFFFFF");
        ui.rect("line").position(split, 146).size(1, 270).color("#E1E7F5");
        ui.text("label").position(28, 146).text("每次专注").fontSize(16).color("#526284");
        ui.text("value").position(28, 177).fontSize(36).color(colors.primary)
            .text(std::to_string(int(plan->minutes.get())) + " 分钟");

        // Tab 按声明顺序移动。控件已经支持方向键、空格和 Enter。
        components::slider(ui, "duration").theme(colors).position(28, 233).size(split - 56, 32)
            .accessibleName("专注时长，单位为分钟").range(5, 60).step(5).bind(plan->minutes);
        components::checkbox(ui, "notify").theme(colors).position(18, 278).size(split - 40, 36)
            .text("结束时提醒我").bind(plan->reminder);
        components::button(ui, "apply").theme(colors).position(28, 333).size(split - 56, 42)
            .text("应用设置").radius(10).onClick([plan] {
                plan->applied = "已应用   " + std::to_string(int(plan->minutes.peek())) + " 分钟"
                    + (plan->reminder.peek() ? "，开启提醒" : "，关闭提醒");
            });
        ui.text("status").position(28, 391).text(plan->applied).fontSize(14).color("#526284");

        ui.text("help").position(split + 26, 146).text("键盘操作").fontSize(19).color(colors.text);
        const auto hint = [&](std::string key, float y, const char* action) {
            ui.rect("cap." + key).position(split + 26, y).size(94, 31).radius(7).color("#EDF2FF");
            ui.text("key." + key).position(split + 26, y).size(94, 31).text(key)
                .horizontalAlign(eui::HorizontalAlign::Center).verticalAlign(eui::VerticalAlign::Center)
                .fontSize(14).color(colors.primary);
            ui.text("action." + key).position(split + 132, y + 6).text(action).fontSize(15).color("#526284");
        };
        hint("Tab", 188, "下一个控件");
        hint("Shift + Tab", 236, "上一个控件");
        hint("左右方向键", 284, "调整时长");
        hint("Space", 332, "切换提醒");
        hint("Enter", 380, "按下按钮");
    });
}

} // namespace app
