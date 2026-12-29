#include "eui_neo.h"
#include <algorithm>
#include <string>

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}.title("局部更新 · 咖啡订单")
        .pageId("reactive_regions").logicalWindowSize(760, 480).clearColor("#F5F7FC");
    return config;
}

struct Product {
    const char* name;
    int price;
    eui::Signal<int> cups{1};
    unsigned builds = 0;
};

struct Order {
    Product latte{"燕麦拿铁", 24};
    Product tea{"茉莉冷萃", 18};
    unsigned totalBuilds = 0;
};

void compose(eui::Ui& ui, const eui::Screen& screen) {
    auto* order = &ui.state<Order>("order");
    auto theme = components::theme::light();
    theme.primary = "#4867DA";
    const float w = std::clamp(screen.width - 72, 440.f, 900.f);
    const float x = (screen.width - w) / 2, card = (w - 16) / 2;
    ui.text("series").position(x, 28).text("EUI-NEO   /   02   REGIONS")
        .fontSize(14).fontWeight(700).color("#4867DA");
    ui.text("title").position(x, 55).text("咖啡订单").fontSize(30).color("#00113F");
    ui.text("hint").position(x, 69).size(w, 25).horizontalAlign(eui::HorizontalAlign::Right)
        .text("调整杯数，观察各区域的组合次数").fontSize(15).color("#526284");

    // 两个商品各自订阅自己的杯数。持久回调按值捕获尺寸和页面状态指针。
    const auto product = [&](const std::string& id, float left, Product* item) {
        ui.stack(id).position(left, 116).size(card, 188).reactiveContent([=](eui::Ui& body) {
            const int n = item->cups.get();
            body.rect(id + ".bg").size(card, 188).radius(18).color("#FFFFFF");
            body.text(id + ".name").position(22, 20).text(item->name).fontSize(20).color("#00113F");
            body.text(id + ".price").position(22, 53).fontSize(15).color("#526284")
                .text("¥" + std::to_string(item->price) + " / 杯");
            body.text(id + ".count").position(0, 96).size(card, 40)
                .horizontalAlign(eui::HorizontalAlign::Center).text(std::to_string(n)).fontSize(30).color("#00113F");
            components::button(body, id + ".less").position(22, 92).size(52, 44)
                .theme(theme, false).text("−").accessibleName("减少杯数")
                .preserveFocusOnPress().disabled(n == 0).onClick([item, n] { item->cups = n - 1; });
            components::button(body, id + ".more").position(card - 74, 92).size(52, 44)
                .theme(theme).text("+").accessibleName("增加杯数")
                .preserveFocusOnPress().disabled(n == 99).onClick([item, n] { item->cups = n + 1; });
            body.text(id + ".builds").position(22, 151).fontSize(14).color("#4867DA")
                .text("组合次数   " + std::to_string(++item->builds));
        });
    };
    product("latte", x, &order->latte);
    product("tea", x + card + 16, &order->tea);

    // 合计同时订阅两种商品。计数器只是普通字段，避免计数本身触发刷新。
    ui.stack("total").position(x, 322).size(w, 124).reactiveContent([order, w](eui::Ui& body) {
        const int sum = order->latte.cups.get() * order->latte.price
                      + order->tea.cups.get() * order->tea.price;
        body.rect("bill").size(w, 124).radius(18).color("#0F2661");
        body.text("label").position(24, 20).text("订单合计").fontSize(16).color("#BDCEFF");
        body.text("amount").position(24, 49).text("¥ " + std::to_string(sum)).fontSize(38).color("#FFFFFF");
        body.text("builds").position(0, 71).size(w - 24, 26).fontSize(15).color("#BDCEFF")
            .horizontalAlign(eui::HorizontalAlign::Right)
            .text("组合次数   " + std::to_string(++order->totalBuilds));
    });
}

} // namespace app
