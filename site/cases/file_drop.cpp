#include "eui_neo.h"
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace app {

struct Batch {
    std::size_t count = 0;
    std::vector<std::string> names;
    std::string source;
};

eui::Signal<Batch> latest;

void receive(const eui::FileDropEvent& event, const char* source) {
    // 只保留前三个名称用于预览，不打开文件，也不展示完整路径。
    Batch batch{event.paths.size(), {}, source};
    for (const auto& path : event.paths) {
        const auto end = path.find_last_not_of("/\\");
        if (end == std::string::npos) continue;
        const auto slash = path.find_last_of("/\\", end);
        const auto start = slash == std::string::npos ? 0 : slash + 1;
        batch.names.push_back(path.substr(start, end + 1 - start));
        if (batch.names.size() == 3) break;
    }
    latest.set(std::move(batch));
}

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("文件拖放").pageId("file_drop")
        .logicalWindowSize(760, 480).clearColor("#F5F7FC")
        // 没有可靠落点，或者没有命中交互节点时，由窗口接收。
        .onFileDrop([](const eui::FileDropEvent& e) { receive(e, "窗口"); });
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    const float w = std::max(240.f, screen.width - 72);
    const auto& batch = latest.get();
    ui.text("series").position(36, 28).text("EUI-NEO   /   03   FILE DROP")
        .fontSize(14).fontWeight(700).color("#4867DA");
    ui.text("title").position(36, 56).text("文件拖放").fontSize(30).fontWeight(750).color("#00113F");
    components::button(ui, "clear").position(w - 54, 54).size(90, 36).text("清空")
        .theme(components::theme::light(), false).radius(10).disabled(!batch.count)
        .onClick([] { latest.set(Batch{}); });

    // 控件已处理的拖入不会再次触发窗口回调。
    ui.rect("target").position(36, 114).size(w, 150).radius(18)
        .color("#E6EDFF").border(1, "#A6BAF5")
        .onFileDrop([](const eui::FileDropEvent& e, const eui::Rect&) { receive(e, "拖放区"); });
    ui.text("tray").position(36, 136).size(w, 38).icon(0xF019).fontSize(30)
        .horizontalAlign(eui::HorizontalAlign::Center).color("#4867DA");
    ui.text("prompt").position(36, 184).size(w, 28).text("把文件或文件夹拖到这里")
        .horizontalAlign(eui::HorizontalAlign::Center).fontSize(19).fontWeight(700).color("#1E3679");
    ui.text("hint").position(36, 220).size(w, 22).text("支持多选拖入，仅预览名称")
        .horizontalAlign(eui::HorizontalAlign::Center).fontSize(14).color("#435885");

    ui.rect("card").position(36, 282).size(w, 166).radius(18).color("#FFFFFF");
    ui.text("recent").position(60, 300).text("最近一次拖入").fontWeight(700).fontSize(16).color("#00113F");
    ui.text("source").position(60, 301).size(w - 48, 24).fontSize(14).color("#4867DA")
        .horizontalAlign(eui::HorizontalAlign::Right)
        .text(batch.count ? batch.source + "  /  " + std::to_string(batch.count) + " 项" : "");
    if (!batch.count)
        ui.text("empty").position(60, 356).text("等待拖入文件").fontSize(16).color("#526284");
    for (std::size_t i = 0; i < batch.names.size(); ++i) {
        const auto id = std::to_string(i);
        const float y = 338 + 32.f * i;
        ui.text("index." + id).position(60, y).text("0" + std::to_string(i + 1)).fontSize(15).color("#4867DA");
        ui.text("name." + id).position(100, y).size(w - 88, 24).text(batch.names[i])
            .overflow(eui::overflow::Ellipsis).fontSize(15).color("#253965");
    }
}

} // namespace app
