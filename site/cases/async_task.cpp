#include "eui_neo.h"
#include <algorithm>
#include <chrono>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace app {

using Week = std::vector<float>;
constexpr auto key = "weekly.occupancy";
unsigned request = 0;
eui::Signal<Week> chart;
eui::Signal<std::string> statusText;

void refresh() {
    const unsigned id = ++request;
    statusText = "正在计算";
    // 同一个 key 重启时，旧结果不会覆盖新结果。工作线程只使用按值捕获的请求号。
    const bool started = async::restart(key, [id](const async::CancelToken& token) {
        constexpr unsigned base[] = {3, 2, 5, 3, 6, 8, 6};
        Week values;
        for (unsigned day = 0; day < 7; ++day) {
            unsigned booked = 0;
            // 模拟逐批读取 100 个座位，每批之间允许取消。这里不操作 UI。
            for (unsigned seat = 0; seat < 100; seat += 10) {
                if (token.canceled()) return async::failure<Week>("已取消");
                std::this_thread::sleep_for(std::chrono::milliseconds(25));
                booked += base[day] + (day + seat / 50 + id) % 3;
            }
            values.push_back(booked / 100.f);
        }
        return async::success(std::move(values));
    }, [](const async::Result<Week>& result) {
        // 完成回调由 UI 线程执行。取消时不会进入这个回调。
        if (result.ok) chart = result.value;
        statusText = result.ok ? "计算完成" : result.error;
    });
    if (!started) statusText = "未能启动";
}

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("后台任务").pageId("async_task")
        .logicalWindowSize(760, 480).clearColor("#F5F7FC").onStart(refresh);
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    const float w = std::max(264.f, screen.width - 72);
    auto theme = components::theme::light();
    theme.primary = "#4867DA";
    theme.text = "#00113F";
    ui.text("series").position(36, 28).text("EUI-NEO   /   05   ASYNC")
        .fontSize(14).fontWeight(700).color("#4867DA");
    ui.text("title").position(36, 56).text("可取消的后台任务").fontSize(30).fontWeight(750).color(theme.text);
    const auto& values = chart.get();
    if (values.empty()) {
        ui.rect("waiting").position(36, 114).size(w, 242).color("#FFFFFF").radius(18);
        ui.text("hint").position(36, 224).size(w, 28).horizontalAlign(eui::HorizontalAlign::Center)
            .text("等待第一份完整的周报").fontSize(17).color("#526284");
    } else {
        components::barChart(ui, "week").position(36, 114).size(w, 242).theme(theme)
            .title("一周上座率 · 模拟数据").values(values)
            .labels({"周一", "周二", "周三", "周四", "周五", "周六", "周日"})
            .colors({"#4867DA", "#4867DA", "#4867DA", "#4867DA", "#4867DA", "#EC9456", "#EC9456"});
    }

    const bool running = async::running(key);
    components::button(ui, "start").position(36, 382).size(136, 44).theme(theme).radius(12)
        .text(running ? "重新开始" : "刷新周报").onClick(refresh);
    components::button(ui, "cancel").position(186, 382).size(96, 44).theme(theme, false)
        .text("取消").radius(12).disabled(!running).onClick([] {
            if (async::cancel(key)) statusText = "已取消";
        });
    ui.text("status").position(w >= 480 ? 306.f : 36.f, w >= 480 ? 395.f : 434.f)
        .text("请求 " + std::to_string(request) + "  /  " + statusText.get())
        .fontSize(15).color("#526284");
}

} // namespace app
