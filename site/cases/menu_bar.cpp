#include "eui_neo.h"
#include <algorithm>
#include <string>
#include <vector>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("级联菜单").pageId("menu_bar")
        .logicalWindowSize(760, 480).clearColor("#F5F7FC");
    return config;
}

struct Poster {
    eui::Color ink = "#112C75", accent = "#A9C6FF";
    std::string title = "山野来信";
    int size = 32;
    bool showDate = true;
};

void compose(eui::Ui& ui, const eui::Screen& screen) {
    auto* poster = &ui.state<Poster>("settings");
    auto colors = components::theme::light();
    colors.text = "#00113F";
    colors.surfaceHover = "#EAF0FF";
    colors.surfaceActive = "#D7E2FF";
    const float width = std::max(480.f, screen.width - 72);
    ui.text("series").position(36, 28).text("EUI-NEO   /   09   MENU")
        .fontSize(14).fontWeight(700).color("#4867DA");
    ui.text("title").position(36, 55).text("用级联菜单设计海报").fontSize(30).color(colors.text);

    // 每个叶子菜单项绑定一个操作。父菜单持有子项列表。
    using Item = components::ContextMenuItem;
    const std::vector<Item> palettes{
        {"海蓝", [poster] { poster->ink = "#112C75"; poster->accent = "#A9C6FF"; }},
        {"紫藤", [poster] { poster->ink = "#473076"; poster->accent = "#D4BBFF"; }},
        {"暖阳", [poster] { poster->ink = "#903A2E"; poster->accent = "#FFD897"; }}
    };
    Item larger("增大字号", [poster] { poster->size += 4; });
    Item smaller("减小字号", [poster] { poster->size -= 4; });
    larger.enabled = poster->size < 44;
    smaller.enabled = poster->size > 20;
    components::menuBar(ui, "bar").position(36, 116).screen(width + 36, screen.height)
        .height(44).menuWidth(154).theme(colors).menus({
            {"外观", {{"配色方案", palettes}, larger, smaller, Item::separatorItem(),
                      {"恢复默认", [poster] { *poster = Poster{}; }}}},
            {"文案", {{"山野来信", [poster] { poster->title = "山野来信"; }},
                      {"海边漫步", [poster] { poster->title = "海边漫步"; }},
                      {"星空夜话", [poster] { poster->title = "星空夜话"; }}}},
            {"视图", {{poster->showDate ? "隐藏日期" : "显示日期",
                      [poster] { poster->showDate = !poster->showDate; }}}}
        });

    const float side = width / 2;
    ui.text("label").position(36, 205).text("海报设置").fontSize(21).color(colors.text);
    ui.text("help").position(36, 247).size(side - 20, 94).fontSize(16).lineHeight(29)
        .text("在外观菜单里换一组颜色。\n试试用方向键进入子菜单，\n按 Enter 选择，按 Esc 收起。").wrap().color("#526284");
    ui.text("summary").position(36, 400).fontSize(16).color("#4867DA")
        .text("标题字号   " + std::to_string(poster->size) + (poster->showDate ? "   /   显示日期" : "   /   隐藏日期"));
    ui.stack("preview").position(36 + side, 182).size(side, 264).content([&] {
        ui.rect("paper").size(side, 264).color(poster->ink).radius(18);
        ui.rect("disc").position(side - 126, 24).size(102, 102).radius(51).color(poster->accent);
        ui.rect("cut").position(side - 105, 20).size(76, 76).radius(38).color(poster->ink);
        ui.text("edition").position(24, 27).text("VOL. 09").fontSize(14).color(poster->accent);
        ui.text("headline").position(24, 138).text(poster->title).fontSize(float(poster->size)).color("#FFFFFF");
        if (poster->showDate)
            ui.text("date").position(24, 213).text("09   /   18     SAT").fontSize(15).color(poster->accent);
    });
}

} // namespace app
