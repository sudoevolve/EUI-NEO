#pragma once

#include "eui_neo.h"

namespace gallery {

// Each statement is copied independently into a compose(eui::Ui& ui, ...) body.
// Keep them executable so the unit suite also checks the public API and IDs.
inline void buildStarters(eui::Ui& ui) {
    ui.text("example.txt.display").text("Gallery Title").fontSize(48.f).lineHeight(58.f);
    ui.text("example.txt.h1").text("Section Header").fontSize(36.f).lineHeight(46.f);
    ui.text("example.txt.h2").text("Component Name").fontSize(28.f).lineHeight(38.f);
    ui.text("example.txt.body").text("Body text").fontSize(20.f).lineHeight(30.f);
    ui.text("example.txt.small").text("Secondary metadata").fontSize(15.f).lineHeight(24.f);
    ui.text("example.txt.overflow.title").text("Text Overflow").fontSize(22.f);
    ui.text("example.txt.overflow.clip").size(160.f, 28.f).text("Clip text at the edge of the box")
        .fontSize(20.f).lineHeight(28.f).overflow(eui::overflow::Clip);
    ui.text("example.txt.overflow.ellipsis").width(160.f).text("Truncate a long line of text")
        .fontSize(20.f).lineHeight(28.f).maxLines(1).overflow(eui::overflow::Ellipsis);
    ui.text("example.txt.overflow.multiline").width(160.f).text("Wrap a long paragraph over two lines and truncate the rest")
        .fontSize(20.f).lineHeight(28.f).wrap().maxLines(2).overflow(eui::overflow::Ellipsis);

    components::button(ui, "example.button")
        .size(160, 44).text("Save")
        .onClick([] { /* Save changes here. */ });

    components::checkbox(ui, "example.check")
        .text("Remember me")
        .bind(ui.state<eui::Signal<bool>>("remember"));

    components::input(ui, "example.input")
        .size(260, 40).placeholder("Type here")
        .bind(ui.state<eui::Signal<std::string>>("draft"));

    components::input(ui, "example.password")
        .size(260, 40).password().placeholder("Password")
        .bind(ui.state<eui::Signal<std::string>>("password"));

    components::input(ui, "example.editor")
        .size(320, 120).multiline(true).placeholder("Write notes...")
        .bind(ui.state<eui::Signal<std::string>>("notes"));

    components::toggleSwitch(ui, "example.switch")
        .bind(ui.state<eui::Signal<bool>>("enabled"));

    components::radio(ui, "example.radio")
        .text("Option A").bind(ui.state<eui::Signal<bool>>("option"));

    components::slider(ui, "example.slider")
        .range(0, 100).step(1).size(240, 32)
        .bind(ui.state<eui::Signal<float>>("volume"));

    components::progress(ui, "example.progress")
        .size(240, 12).value(0.65f);

    components::stepper(ui, "example.stepper")
        .base(10).step(5).min(0).max(9999).digits(4).showBasePrefix(false)
        .bind(ui.state<eui::Signal<long long>>("quantity"));

    components::stepper(ui, "example.hex")
        .base(16).bitWidth(16)
        .bind(ui.state<eui::Signal<long long>>("hex"));

    components::stepper(ui, "example.binary")
        .base(2).bitWidth(8)
        .bind(ui.state<eui::Signal<long long>>("binary"));

    components::tabs(ui, "example.tabs")
        .items({"Home", "Notes", "Settings"})
        .bind(ui.state<eui::Signal<int>>("tab"));

    components::segmented(ui, "example.segmented")
        .items({"Day", "Week", "Month"})
        .bind(ui.state<eui::Signal<int>>("period"));

    components::dropdown(ui, "example.dropdown")
        .items({"Draft", "Review", "Published"})
        .bind(ui.state<eui::Signal<int>>("status"));

    components::dataTable(ui, "example.table")
        .size(420, 180).columns({"Name", "Status"})
        .rows({{"Core", "Active"}, {"Docs", "Review"}});

    components::lineChart(ui, "example.line")
        .size(320, 200).values({0.1f, 0.5f, 0.3f, 0.8f});

    components::barChart(ui, "example.bar")
        .size(320, 200).values({0.1f, 0.5f, 0.3f, 0.8f});

    components::pieChart(ui, "example.pie")
        .size(320, 200).values({30, 50, 20}).labels({"A", "B", "C"});

    components::card(ui, "example.card")
        .size(280, 120).content([&] {
            ui.text("card.title").text("Welcome");
        });

    components::virtualList(ui, "example.virtual")
        .size(320, 200).itemCount(1000000).rowHeight(32)
        .bind(ui.state<eui::Signal<double>>("listOffset"))
        .row([](eui::Ui& row, const std::string& id, auto index, float w, float h) {
            row.text(id + ".text").size(w, h).text("Row " + std::to_string(index));
        });

    components::scrollView(ui, "example.scroll")
        .size(320, 180).gap(4)
        .bind(ui.state<eui::Signal<float>>("scrollOffset"))
        .content([](eui::Ui& body) {
            for (int i = 0; i < 30; ++i)
                body.text("line." + std::to_string(i)).size(260, 24).text(std::to_string(i));
        });

    components::markdown(ui, "example.markdown")
        .width(320).markdown("# Hello\n\nThis is **Markdown**.");

    components::navbar(ui, "example.nav")
        .size(220, 400).items({{"home", "Home", 0xF015, 0}, {"settings", "Settings", 0xF013, 1}});

    components::sidebar(ui, "example.sidebar")
        .size(640, 480).title("Settings").open();

    components::dialog(ui, "example.dialog")
        .screen(640, 480).title("Confirm").message("Save changes?").open();

    components::toast(ui, "example.toast")
        .screen(640, 480).title("Saved").message("Changes saved").visible();

    components::contextMenu(ui, "example.menu")
        .screen(640, 480).items({"Open", "Save"}).open();

    components::datePicker(ui, "example.date")
        .screen(640, 480).date(2026, 12, 27).open();

    components::timePicker(ui, "example.time")
        .screen(640, 480).time(9, 30).open();

    components::colorPicker(ui, "example.color")
        .screen(640, 480).bind(ui.state<eui::Signal<eui::Color>>("swatch")).open();

    components::carousel(ui, "example.carousel")
        .size(480, 260).items({{"cover.png", "First", "Photo"}, {"detail.png", "Next", "Photo"}})
        .bind(ui.state<eui::Signal<float>>("slide"));

    components::workshop::heartSwitch(ui, "example.like")
        .size(64, 64).bind(ui.state<eui::Signal<bool>>("liked"));

    components::workshop::neumorphicButton(ui, "example.soft")
        .size(200, 64).text("Click me");

    components::workshop::tiltCard(ui, "example.tilt")
        .size(300, 180).title("Hover me");
}

} // namespace gallery
