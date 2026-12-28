#include "modules/keyboard/keyboard.h"

#include <cassert>
#include <string>

int main() {
    modules::keyboard::KeyboardOptions options;
    options.mode = modules::keyboard::KeyboardMode::Symbols;
    options.theme = modules::keyboard::KeyboardTheme::Night;
    options.onText = [](const std::string&) {};
    options.onAction = [](modules::keyboard::KeyboardAction) {};

    modules::keyboard::KeyboardController controller;
    assert(!controller.visible());
    controller.show(options);
    assert(controller.visible());
    assert(controller.mode() == modules::keyboard::KeyboardMode::Symbols);
    controller.setMode(modules::keyboard::KeyboardMode::MoreSymbols);
    assert(controller.mode() == modules::keyboard::KeyboardMode::MoreSymbols);
    controller.setMode(modules::keyboard::KeyboardMode::Letters);
    assert(controller.mode() == modules::keyboard::KeyboardMode::Letters);
    assert(controller.uppercase());
    controller.setUppercase(false);
    assert(!controller.uppercase());
    controller.hide();
    assert(!controller.visible());

    const core::Color accent{0.92f, 0.28f, 0.46f, 1.0f};
    const auto light = modules::keyboard::KeyboardStyle::light(accent);
    const auto night = modules::keyboard::KeyboardStyle::night(accent);
    assert(light.key.a > 0.0f);
    assert(night.key.a > 0.0f);
    assert(light.primaryKey.r == accent.r);
    assert(night.primaryKey.g == accent.g);

    std::string single;
    std::string multi;
    modules::keyboard::KeyboardPanelController panel({
        {"single.input", single},
        {"multi.input", multi, true},
    });
    panel.bindInput("single.input", single);
    panel.setAppearance(modules::keyboard::KeyboardTheme::Light, accent);

    using modules::keyboard::KeyboardAction;
    using modules::keyboard::KeyboardMode;
    core::dsl::Ui ui;
    std::string output;
    KeyboardAction lastAction{};
    options.mode = KeyboardMode::Letters;
    options.onText = [&](const std::string& text) { output += text; };
    options.onAction = [&](KeyboardAction action) { lastAction = action; };
    controller.show(options);
    const auto compose = [&] {
        ui.begin("keyboard");
        controller.compose(ui, "kbd", 760, 350);
        ui.end();
    };
    const auto tap = [&](const std::string& position) {
        const auto* key = ui.find("kbd.key." + position + ".button.bg");
        if (!key || !key->onPress || !key->onRelease) return false;
        key->onPress({}, {});
        key->onRelease({}, {});
        return true;
    };
    compose();
    if (!tap("0.0") || output != "Q" || !tap("2.0") || controller.uppercase()) return 1;
    compose();
    if (!tap("0.0") || output != "Qq" || !tap("3.0") || controller.mode() != KeyboardMode::Symbols) return 2;
    compose();
    if (!tap("0.0") || output != "Qq1" || !tap("2.0") || controller.mode() != KeyboardMode::MoreSymbols) return 3;
    compose();
    const auto* tm = ui.find("kbd.key.2.4.button.bg");
    if (!tm || tm->accessibleName != "TM" || !tm->onPress || tm->onFrame) return 4;
    tm->onPress({}, {});
    compose();
    tm = ui.find("kbd.key.2.4.button.bg");
    if (!tm || !tm->onFrame || !tm->onRelease) return 5;
    const auto symbol = core::dsl::utf8(0x2122);
    tm->onFrame(0.30f);
    if (output != "Qq1" + symbol) return 6;
    tm->onFrame(0.06f);
    tm->onRelease({}, {});
    tm->onFrame(0.12f);
    if (output != "Qq1" + symbol + symbol) return 7;
    if (!tap("2.8") || lastAction != KeyboardAction::Backspace || !tap("3.1") ||
        lastAction != KeyboardAction::Space || !tap("3.2") || lastAction != KeyboardAction::Enter) return 8;
    if (!tap("3.0") || controller.mode() != KeyboardMode::Letters) return 9;
    compose();
    if (!tap("3.3") || controller.visible()) return 10;
    return 0;
}
