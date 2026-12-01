#include "eui_neo.h"

#include <cmath>
#include <filesystem>
#include <iostream>

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}
bool close(float a, float b) { return std::fabs(a - b) < 0.02f; }
float width(const std::string& text) { return core::TextPrimitive::measureTextWidth(text, {}, 20.f); }
}

int main() {
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();
    core::TextPrimitive::setDefaultFontFiles((root / "assets/JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf").string(), {});
    core::TextStyle style;
    style.text = "ABCDEFGHIJKLMN";
    style.fontSize = 20.f;
    style.lineHeight = 26.f;
    style.maxWidth = width("ABCD") + 0.1f;
    const auto measure = [&](const core::TextStyle& value) { return core::TextPrimitive::measureTextSize(value); };
    bool passed = check(close(measure(style).x, width(style.text)), "Visible changed the legacy width");
    style.overflow = core::overflow::Clip;
    passed = check(close(measure(style).x, style.maxWidth), "Clip did not constrain width") && passed;
    style.overflow = core::overflow::Ellipsis;
    style.maxWidth = width("AB\xE2\x80\xA6") + .1f;
    passed = check(close(measure(style).x, width("AB\xE2\x80\xA6")), "Ellipsis did not reserve its width") && passed;
    core::TextPrimitive primitive;
    primitive.setStyle(style);
    passed = check(primitive.isTruncated() && close(primitive.measuredSize().x, measure(style).x),
                   "Measurement and rendered layout disagree") && passed;
    passed = check(primitive.style().text == style.text, "Truncation modified the original text") && passed;
    primitive.setMaxWidth(1000.f);
    passed = check(!primitive.isTruncated(), "Widening did not invalidate truncation") && passed;
    primitive.setMaxWidth(style.maxWidth);
    primitive.setOverflow(core::overflow::Visible);
    passed = check(!primitive.isTruncated() && close(primitive.measuredSize().x, width(style.text)),
                   "Changing overflow left stale layout") && passed;
    primitive.setText("A\nB\nC");
    primitive.setMaxLines(2);
    passed = check(primitive.isTruncated() && close(primitive.measuredSize().y, 52.f), "maxLines ignored explicit newlines") && passed;
    primitive.setMaxLines(0);
    passed = check(!primitive.isTruncated() && close(primitive.measuredSize().y, 78.f), "Unlimited lines did not restore text") && passed;

    for (const std::string& cluster : {std::string("e\xCC\x81"), std::string(u8"中"),
         std::string(u8"👩‍💻"), std::string(u8"🇨🇳"), std::string(u8"👍🏽")}) {
        style.text = cluster + "XXXXXX";
        style.maxWidth = width(cluster + u8"…") - .5f;
        passed = check(close(measure(style).x, std::min(style.maxWidth, width(u8"…"))),
                       "Ellipsis split a combining or emoji sequence") && passed;
    }
    style.text = "ABCD\nEFGH\nIJKL";
    style.maxWidth = 1000.f;
    style.maxLines = 2;
    passed = check(close(measure(style).y, 52.f), "Ellipsis ignored maxLines") && passed;
    style.text = "AB\n";
    style.maxLines = 1;
    primitive.setStyle(style);
    passed = check(primitive.isTruncated(), "Hidden trailing newline was not detected") && passed;
    style.text.clear();
    primitive.setStyle(style);
    passed = check(!primitive.isTruncated() && close(measure(style).x, 0.f), "Empty text gained an ellipsis") && passed;
    style.text = "ABCDEFGHIJKLMN";
    style.maxWidth = 1.f;
    passed = check(close(measure(style).x, 1.f), "Ellipsis wider than viewport escaped its bound") && passed;

    eui::Ui ui;
    for (const float available : {140.f, 70.f, 210.f}) {
        ui.begin("wrapping");
        ui.column("column").width(available).height(eui::SizeValue::wrapContent()).content([&] {
            ui.text("wrapped").width(eui::SizeValue::fill()).text("ABCDEFGHIJKLMNOPQRSTUVWXYZ")
                .fontSize(20.f).lineHeight(26.f).wrap().maxLines(3).overflow(eui::overflow::Ellipsis).build();
            ui.rect("following").size(10.f, 10.f).build();
        }).build();
        ui.end();
        ui.layout(500.f, 500.f);
        style.text = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        style.wrap = true;
        style.maxWidth = available;
        style.maxLines = 3;
        const float height = measure(style).y;
        passed = check(close(ui.find("wrapped")->frame.height, height) &&
            close(ui.find("following")->frame.y, height) && close(ui.find("column")->frame.height, height + 10.f),
            "Wrapped fill text height did not follow allocated width") && passed;

        ui.begin("stack");
        ui.stack("root").width(available).height(eui::SizeValue::wrapContent()).content([&] {
            ui.text("wrapped").width(eui::SizeValue::fill()).text(style.text).fontSize(20.f).lineHeight(26.f)
                .wrap().maxLines(3).overflow(eui::overflow::Ellipsis).build();
        }).build();
        ui.end();
        ui.layout(500.f, 500.f);
        passed = check(close(ui.find("root")->frame.height, height), "Stack did not grow after fill text wrapped") && passed;

        ui.begin("flex");
        ui.row("root").width(available).height(eui::SizeValue::wrapContent()).content([&] {
            ui.text("wrapped").width(40.f).flexGrow().text(style.text).fontSize(20.f).lineHeight(26.f)
                .wrap().maxLines(3).overflow(eui::overflow::Ellipsis).build();
            ui.rect("fixed").size(20.f, 10.f).build();
        }).build();
        ui.end();
        ui.layout(500.f, 500.f);
        style.maxWidth = available - 20.f;
        passed = check(close(ui.find("wrapped")->frame.width, available - 20.f) &&
            close(ui.find("root")->frame.height, measure(style).y), "Flex growth kept stale wrapped height") && passed;

        ui.begin("maximum");
        ui.text("wrapped").maxSize(available, 0.f).text(style.text).fontSize(20.f).lineHeight(26.f)
            .wrap().maxLines(3).overflow(eui::overflow::Ellipsis).build();
        ui.end();
        ui.layout(500.f, 500.f);
        style.maxWidth = available;
        passed = check(close(ui.find("wrapped")->frame.height, measure(style).y), "maxSize was ignored during wrapping") && passed;
    }
    ui.begin("style");
    components::text(ui, "styled", style).width(120.f).build();
    components::button(ui, "button").size(40.f, 28.f).text("A long button label").build();
    ui.end();
    passed = check(ui.find("styled")->overflow == style.overflow && ui.find("styled")->maxLines == style.maxLines,
                   "Themed text discarded overflow style") && passed;
    passed = check(ui.find("button.text")->overflow == core::overflow::Ellipsis &&
        ui.find("button.text")->maxLines == 1 && ui.find("button.text")->text == "A long button label",
        "Button label lost its default truncation or full source") && passed;
    std::cout << (passed ? "Text overflow checks passed\n" : "Text overflow checks failed\n");
    return passed ? 0 : 1;
}
