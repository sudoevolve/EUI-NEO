#include "apps/gallery/gallery_source.h"
#include "apps/gallery/gallery_starters.h"

#include <iostream>

int main() {
    eui::Ui ui;
    ui.begin("starters");
    gallery::buildStarters(ui);
    ui.end();
    if (!ui.find("example.check") || !ui.find("example.virtual") || !ui.find("example.tilt")) return 3;
    for (const auto* id : {"control.primary", "control.input", "control.checkbox", "control.slider",
             "control.dropdown", "control.table", "control.window", "control.chart.line", "control.chart.bar",
             "control.chart.pie", "control.stepper.hex", "control.stepper.bin", "control.stepper.dec",
             "control.radio.b", "control.switch", "control.editor", "control.password",
             "control.tabs", "control.segmented", "control.progress", "feedback.dialog", "feedback.context",
             "feedback.datepicker", "feedback.timepicker", "feedback.colorpicker", "feedback.toast",
             "anim.matrix.flipX", "setting.motion.switch", "style.markdown.preview", "layout.virtual.viewport",
             "layout.scroll.viewport", "layout.loader", "gallery.navbar", "gallery.inspect", "workshop.heart.switch",
             "workshop.tilt.card", "workshop.neumorphic.button", "bing.media.carousel", "page.body.scrollview.0"}) {
        const auto text = gallery::sourceFor(std::string("gallery.loader.") + id);
        const auto starter = gallery::starterFor(text);
        for (const auto* option : {".password()", ".multiline(true)", ".base(2)", ".base(10)", ".base(16)"})
            if (text.find(option) != std::string::npos && starter.find(option) == std::string::npos) return 5;
        if (starter.find("components::") != 0 || starter.find("example.") == std::string::npos) {
            std::cerr << "No runnable example: " << id << '\n';
            return 4;
        }
        if (text.find("// apps/gallery/") != 0 || text.find("\ncomponents::") == std::string::npos ||
            text.size() < 3 || text.substr(text.size()-3) != ");\n") {
            std::cerr << "Missing or incomplete source: " << id << '\n';
            return 1;
        }
    }
    for (const auto* key : {"display", "h1", "h2", "body", "small", "overflow.title",
                            "overflow.clip", "overflow.ellipsis", "overflow.multiline"}) {
        const auto id = std::string("txt.") + key;
        const auto code = gallery::sourceFor("gallery.pages.style." + id);
        const auto starter = gallery::starterFor(code);
        if (code.find("\nui.text(\"" + id + "\")") == std::string::npos ||
            starter.find("ui.text(\"example." + id + "\")") != 0 ||
            !ui.find("example." + id) || code.find("scrollView") != std::string::npos) {
            std::cerr << "Wrong source for Style row: " << id << '\n';
            return 6;
        }
    }
    const auto nested = gallery::sourceFor("gallery.layout.loader");
    if (nested.find("layout.loader.toggle") == std::string::npos ||
        nested.find("layout.loader.mode") == std::string::npos ||
        nested.find("layout.flex") != std::string::npos ||
        !gallery::sourceFor("gallery.unrelated").empty()) return 2;
    return 0;
}
