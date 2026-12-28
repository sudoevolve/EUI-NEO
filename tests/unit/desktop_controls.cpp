#include "components/components.h"
#include "core/dsl_runtime.h"
#include "eui/dsl_app.h"
#include "eui/detail/window_size.h"

#include <cmath>
#include <iostream>
#include <limits>

namespace {
int failures = 0;
void require(bool value, const char* message) {
    if (!value) { std::cerr << message << '\n'; ++failures; }
}
bool near(double a, double b) { return std::fabs(a - b) < .01; }

void formAndPopup() {
    core::dsl::Ui ui;
    eui::Signal<int> selected{0};
    eui::Signal<bool> open{false};
    const auto compose = [&] {
        ui.begin("settings");
        components::form(ui, "form").position(20, 30).width(600).padding(12).controlHeight(28).gap(10)
            .row("proxy", "Proxy type", [&](auto& u, float w, float h) {
                components::dropdown(u, "proxy").size(w, h).items({"System", "HTTP", "SOCKS5"}).bind(selected).bindOpen(open)
                    .onChange([](int) {}).onOpenChange([](bool) {}).build();
            })
            .row("address", "Address", [&](auto& u, float w, float h) {
                components::input(u, "address").size(w, h).build();
            }).build();
        ui.end(); ui.layout(800, 600);
    };
    compose();
    auto* label = ui.find("form.proxy.label");
    auto* field = ui.find("proxy");
    require(label && field && near(label->frame.y, field->frame.y) && near(label->frame.height, field->frame.height), "form row label and control are not aligned");
    require(label && label->verticalAlign == core::VerticalAlign::Center, "form label must center in the row");
    require(near(ui.find("form")->frame.height, 90), "closed dropdown must not reserve popup height");
    require(ui.find("form")->orderedChildren.front() == ui.find("form.proxy"), "closed popup changes row order");
    ui.find("proxy.field")->onClick(); compose();
    require(open.get() && ui.find("proxy.popup")->opacity == 1, "controlled dropdown did not open");
    require(ui.find("form")->orderedChildren.back() == ui.find("form.proxy"), "open popup must paint over later form rows");
    require(near(ui.find("proxy")->frame.height, 28) && near(ui.find("address")->frame.y - ui.find("proxy")->frame.y, 38), "popup changes field layout");
    ui.find("proxy.item.2")->onClick(); compose();
    require(selected.get() == 2 && !open.get(), "dropdown selection must update and close");
    require(ui.find("form")->orderedChildren.front() == ui.find("form.proxy"), "closed popup retains elevated order");
    ui.begin("isolation");
    ui.stack("dialog").zIndex(1000).stackingContext().content([&] {
        ui.rect("child.popup").zIndex(5000).build();
    }).build();
    ui.rect("other.dialog").zIndex(2000).build();
    ui.end(); ui.layout(800, 600);
    require(ui.find("dialog")->subtreeMaxZIndex == 1000 && ui.orderedRoots().back() == ui.find("other.dialog"), "dialog internal layers escape stacking context");
}

void sliderRange() {
    core::dsl::Ui ui;
    eui::Signal<float> value{56};
    const auto compose = [&](bool reverse = false) {
        ui.begin("range");
        components::slider(ui, "limit").size(200, 28).bind(value).range(reverse ? 110.f : 10.f, reverse ? 10.f : 110.f).step(5).build();
        ui.end(); ui.layout(400, 100);
    };
    compose();
    require(near(ui.find("limit")->sliderValue, .45f), "range/step order depends on bind order");
    ui.find("limit")->onSliderValueChanged(.687f);
    require(value.get() == 80, "pointer value not converted to business range/step");
    compose(true);
    ui.find("limit.hit")->onKeyEvent({core::InputKey::Right, core::KeyAction::Press, {}});
    require(value.get() == 85, "keyboard ignores business step");
    compose();
    ui.find("limit.hit")->onKeyEvent({core::InputKey::End, core::KeyAction::Press, {}});
    require(value.get() == 110, "End does not reach maximum");
    const auto move = [&](float minimum, float maximum, float step, float start, core::InputKey key) {
        value.set(start);
        ui.begin("ticks");
        components::slider(ui, "ticks").range(minimum, maximum).step(step).bind(value).build();
        ui.end(); ui.layout(400, 100);
        ui.find("ticks.hit")->onKeyEvent({key, core::KeyAction::Press, {}});
        return value.get();
    };
    require(near(move(10, 110, 30, 110, core::InputKey::Left), 100), "Left from unmatched maximum skips previous tick");
    require(near(move(10, 110, 30, 100, core::InputKey::Right), 110), "Right must reach unmatched maximum");
    require(near(move(10, 110, 30, 110, core::InputKey::PageDown), 10), "PageDown must clamp to minimum");
    require(near(move(-25, 300, 30, 300, core::InputKey::PageDown), 5), "PageDown must count ten legal ticks from unmatched maximum");
    require(near(move(10, 110, 200, 110, core::InputKey::Down), 10), "step larger than range must reach minimum");
    require(near(move(10, 110, 200, 10, core::InputKey::Up), 110), "step larger than range must reach maximum");
    require(near(move(0, 1.2f, .4f, 1.2f, core::InputKey::Left), .8f), "fractional aligned maximum must not stall");
    require(near(move(10, 110, 0, 110, core::InputKey::PageDown), 100), "continuous PageDown must retain ten percent behavior");
    ui.begin("fixed");
    components::slider(ui, "fixed").range(42, 42).value(100).onChange([&](float v) { value.set(v); }).build();
    ui.end(); ui.layout(400, 100);
    ui.find("fixed")->onSliderValueChanged(.5f);
    require(value.get() == 42 && ui.find("fixed")->sliderValue == 0, "equal endpoints must produce a finite fixed slider");
    require(ui.find("fixed")->disabled, "fixed slider must not accept pointer dragging");
}

void componentLayout() {
    core::dsl::Ui ui;
    ui.begin("layout");
    components::button(ui, "button").position(10, 20).size(100, 28).zIndex(7).build();
    components::input(ui, "input").position(10, 20).size(100, 28).zIndex(7).build();
    components::checkbox(ui, "checkbox").position(10, 20).size(100, 28).zIndex(7).build();
    components::radio(ui, "radio").position(10, 20).size(100, 28).zIndex(7).build();
    components::toggleSwitch(ui, "switch").position(10, 20).size(100, 28).zIndex(7).build();
    components::slider(ui, "slider").position(10, 20).size(100, 28).zIndex(7).build();
    components::stepper(ui, "stepper").position(10, 20).size(100, 28).zIndex(7).build();
    components::dropdown(ui, "dropdown").position(10, 20).size(100, 28).zIndex(7).build();
    components::dataTable(ui, "table").position(10, 20).size(100, 28).zIndex(7).build();
    ui.end(); ui.layout(800, 600);
    for (const auto* id : {"button", "input", "checkbox", "radio", "switch", "slider", "stepper", "dropdown", "table"}) {
        const auto* node = ui.find(id);
        require(node && near(node->frame.x, 10) && near(node->frame.y, 20) && node->zIndex == 7, "component root position/zIndex not applied");
    }
    ui.begin("flow");
    ui.row("row").size(400, 28).gap(10).content([&] {
        components::button(ui, "a").size(100, 28).build();
        components::input(ui, "b").size(100, 28).flexGrow().margin(5, 0).build();
    }).build();
    ui.end(); ui.layout(800, 600);
    require(near(ui.find("b")->frame.x, 115) && near(ui.find("b")->frame.width, 280), "component margin/flexGrow do not participate in Row layout");

    ui.begin("layout-contract");
    const auto check = [&](auto builder, const char* id) {
        builder.position(10, 20).zIndex(7).flexGrow(2).flexShrink(1).ignoreLayout().build();
        const auto* node = ui.find(id);
        require(node && node->hasX && node->hasY && node->x == 10 && node->y == 20 && node->zIndex == 7 &&
                node->flexGrow == 2 && node->flexShrink == 1 && node->ignoreLayout, "component layout contract incomplete");
    };
    check(components::card(ui, "card"), "card");
    check(components::carousel(ui, "carousel"), "carousel");
    check(components::markdown(ui, "markdown"), "markdown");
    check(components::markdown(ui, "markdown.viewport").viewport(0, 100), "markdown.viewport");
    check(components::mouseArea(ui, "mouse"), "mouse");
    check(components::navbar(ui, "navbar"), "navbar");
    check(components::progress(ui, "progress"), "progress");
    check(components::scroll(ui, "scroll"), "scroll");
    check(components::scrollView(ui, "scrollview"), "scrollview");
    check(components::segmented(ui, "segmented"), "segmented");
    check(components::sidebar(ui, "sidebar"), "sidebar");
    check(components::tabs(ui, "tabs"), "tabs");
    check(components::virtualList(ui, "list"), "list");
    check(components::virtualMasonry(ui, "masonry"), "masonry");
    check(components::barChart(ui, "bars"), "bars");
    check(components::lineChart(ui, "line"), "line");
    check(components::pieChart(ui, "pie"), "pie");
    ui.end();
}

void sizing() {
    using app::detail::nativeWindowSize;
    require(nativeWindowSize(800, 600, 1.5f, 1, 1) == std::make_pair(1200, 900), "Windows logical sizing");
    require(nativeWindowSize(800, 600, 2, 2, 1.25f) == std::make_pair(1000, 750), "Retina logical sizing");
    require(nativeWindowSize(800, 600, 1, 1, 1) == std::make_pair(800, 600), "normal DPI sizing");
    require(nativeWindowSize(0, -1, 0, 0, std::numeric_limits<float>::infinity()) == std::make_pair(1, 1), "invalid sizing inputs");
    app::DslAppConfig config;
    config.logicalWindowSize(800, 600).uiScale(std::numeric_limits<float>::infinity());
    require(config.logicalWindowSizeValue && config.uiScaleValue == 1, "logical config/invalid UI scale");
    config.windowSize(640, 480);
    require(!config.logicalWindowSizeValue, "native size must reset unit mode");
}

void automaticComponents() {
    core::dsl::Ui ui;
    ui.begin("automatic");
    components::checkbox(ui, "plain");
    components::input(ui, "email").size(130, 35);
    ui.stack("container").size(180, 90).content([&] {
        components::button(ui, "nested").text("Save");
    });
    {
        auto named = components::checkbox(ui, "copied").checked(true);
        named.size(120, 36);
        require(!ui.find("copied"), "a chained temporary built before its copy");
    }
    {
        auto named = components::button(ui, "once");
        named.build();
        named.build();
        require(ui.find("once") != nullptr, "explicit build must be immediate");
    }
    components::button(ui, "cancel").cancel();
    try {
        auto failed = components::button(ui, "failed");
        throw std::runtime_error("abort declaration");
    } catch (const std::runtime_error&) {}
    bool rejected = false;
    try { components::checkbox(ui, "plain"); }
    catch (const std::invalid_argument&) { rejected = true; }
    ui.end(); ui.layout(400, 200);
    require(ui.find("plain.hit") && ui.find("email.hit") && ui.find("nested.bg") &&
        ui.find("container")->children.size() == 1 && near(ui.find("copied")->frame.width,120),
        "implicit chain missing from its layout");
    require(rejected && !ui.find("cancel") && !ui.find("failed"), "component cancellation or duplicate");
}

void reactiveSignals() {
    using namespace core::dsl;
    Runtime first, second;
    eui::Signal<int> count{0}, other{1};
    eui::Signal<bool> useCount{true};
    Ui* view = nullptr;
    int builds = 0, fixed = 0;
    const auto page = [&](Ui& ui, const Screen&) {
        view = &ui;
        ui.scope("left", [&] {
            ui.stack("region").size(120, 60).reactiveContent([&](Ui& body) {
                ++builds;
                const int value = useCount.get() ? count.value() : other.get();
                body.text("label").size(90, 30).text(std::to_string(value));
                components::checkbox(body, "switch").bind(useCount);
            });
        });
        ui.stack("fixed").size(60, 60).content([&] { ++fixed; });
    };
    first.compose("page", 300, 200, page);
    second.compose("second", 300, 200, [&](Ui&, const Screen&) { (void)count.get(); (void)other.peek(); });
    count.set(0);
    other = 2;
    require(!first.composeRequested() && !second.composeRequested(), "equal writes or unused signals triggered a refresh");
    count = 3;
    count.set(7);
    require(first.composeRequested() && second.composeRequested() && !second.applyRootUpdate(),
            "readers must wake across windows and page-level reads must recompose");
    require(first.applyRootUpdate() && !first.composeRequested() && builds == 2 && fixed == 1 &&
            view->find("left.label")->text == "7" && view->find("left.switch.hit"), "local batch or scope lost");
    second.compose("second", 300, 200, [](Ui&, const Screen&) {});
    useCount = false;
    require(first.applyRootUpdate() && builds == 3, "branch switch");
    count = 9;
    require(!first.composeRequested() && !second.composeRequested(), "stale read survived composition");
    other.get() += 3;
    other.notify();
    require(first.applyRootUpdate() && view->find("left.label")->text == "5", "in-place notification");
    eui::Signal<int> copy = other;
    copy = 8;
    require(!first.composeRequested(), "copied signal inherited subscribers");
    other = copy;
    require(first.composeRequested(), "signal assignment lost subscribers");
    first.compose("next", 300, 200, [](Ui&, const Screen&) {});
    other = 17;
    require(!first.composeRequested(), "removed page retained subscriptions");
    struct Row { int number; };
    eui::Signal<std::vector<Row>> rows;
    first.compose("list", 300, 200, [&](Ui&, const Screen&) { (void)rows.get(); });
    rows.set({Row{1}});
    require(first.composeRequested(), "non-comparable vector did not notify");
}

void reactiveFanout() {
    using namespace core::dsl;
    for (int readers : {1, 2}) {
        Runtime runtime;
        eui::Signal<int> count;
        int calls = 0;
        Ui* view = nullptr;
        runtime.compose("grid", 800, 300, [&](Ui& ui, const Screen&) {
            view = &ui;
            for (int i = 0; i < 100; ++i) {
                ui.stack("region" + std::to_string(i)).size(80, 30)
                    .reactiveContent([&, i](Ui& body) {
                        ++calls;
                        body.text("value" + std::to_string(i)).size(75, 24)
                            .text(std::to_string(i < readers ? count.get() : i));
                    });
            }
        });
        require(calls == 100, "initial composition skipped a region");
        calls = 0;
        for (int n = 1; n <= 20; ++n) {
            count = 2*n - 1;
            count = 2*n;
            require(runtime.applyRootUpdate() && !runtime.composeRequested(), "batch did not settle");
        }
        require(calls == 20 * readers, "unrelated regions recomposed");
        for (int i = 0; i < 100; ++i) {
            const auto* label = view->find("value" + std::to_string(i));
            require(label && label->text == std::to_string(i < readers ? 40 : i), "wrong region value");
        }
    }
}

void bindingAndScope() {
    core::dsl::Ui ui;
    eui::Signal<bool> old, left, right;
    int calls = 0;
    ui.begin("ids");
    ui.scope("left", [&] {
        components::checkbox(ui, "item").bind(old).bind(left).onChange([&](bool v) {
            require(left.get() == v, "observer saw stale signal");
            ++calls;
        }).build();
    });
    ui.scope("right", [&] {
        components::checkbox(ui, "item").onChange([&](bool) { ++calls; }).bind(right).build();
    });
    auto* original = ui.find("left.item.hit");
    original->onClick();
    ui.find("right.item.hit")->onClick();
    require(left.get() && right.get() && !old.get() && calls == 2, "binding order or replacement");
    eui::Signal<bool> visible{true};
    components::toast(ui, "toast").bindVisible(visible).duration(1)
        .onDismiss([&] { require(!visible.get(), "dismiss before signal write"); ++calls; }).build();
    ui.find("toast.timer")->onTimer();
    require(!visible.get() && calls == 3, "auto dismiss should fall back to dismiss observer");
    bool rejected = false;
    try {
        ui.stack("other").content([&] { ui.scope("left", [&] { ui.rect("item.hit").build(); }); }).build();
    } catch (const std::invalid_argument& e) {
        rejected = std::string(e.what()).find("ids.left.item.hit") != std::string::npos;
    }
    ui.rect("after").build();
    require(rejected && ui.find("left.item.hit") == original &&
            ui.roots().back().get() == ui.find("after"), "duplicate must preserve original index and restore scopes");
}

void componentFocus() {
    core::dsl::Runtime runtime;
    core::dsl::Ui* page = nullptr;
    const auto compose = [&](auto& ui, const auto&) {
        page = &ui;
        ui.scope("form", [&] {
            ui.requestFocus("email");
            components::input(ui, "email").size(200, 32).build();
        });
    };
    runtime.compose("login", 320, 200, compose);
    require(page->isFocused("form.email") && page->isFocused("form.email.hit"), "component focus alias");
    runtime.compose("login", 320, 200, [&](auto& ui, const auto& screen) {
        compose(ui, screen);
        ui.stack("blocked").content([&] {
            ui.rect("disabled").size(20, 20).focusable().disabled().build();
            ui.rect("skipped").size(20, 20).focusable().tabStop(false).build();
        }).build();
        ui.requestFocus("blocked");
    });
    require(page->isFocused("form.email"), "disabled or skipped field received focus");
}

void knownScrollHeight() {
    core::dsl::Ui ui;
    int compositions = 0;
    float availableWidth = 0;
    const auto compose = [&](float height, float offset) {
        ui.begin("scroll-height");
        components::scrollView(ui, "scroll")
            .size(320, 200)
            .scrollbarWidth(8)
            .scrollbarGap(12)
            .contentHeight(height)
            .offset(offset)
            .composeOnScrollOffsetChange()
            .content([&](auto& contentUi, float width, float) {
                ++compositions;
                availableWidth = width;
                contentUi.rect("body")
                    .size(width, 1000)
                    .build();
            })
            .build();
        ui.end();
        ui.layout(320, 200);
    };
    compose(1000, 900);
    require(compositions == 1 && near(availableWidth, 300), "known scroll height must skip measurement composition");
    require(near(ui.find("scroll")->scrollMaxOffset, 800) && near(ui.find("scroll")->scrollOffset, 800),
            "known height must set and clamp runtime bounds");
    require(ui.find("scroll")->composeOnScrollOffsetChange, "viewport scrolling must request composition");
    compose(100, 800);
    require(compositions == 2 && near(availableWidth, 320) && !ui.find("scroll.scroll"),
            "shrinking explicit content must remove scrollbar");
    compose(std::numeric_limits<float>::quiet_NaN(), 0);
    require(compositions > 3 && near(ui.find("scroll")->scrollMaxOffset, 800),
            "invalid explicit height must restore automatic measurement");
    ui.begin("once");
    compositions = 0;
    components::scrollView(ui, "view").size(320, 200).scrollbarGap(12).scrollbarWidth(8)
        .content([&](auto& content) {
            ++compositions;
            content.rect("item").size(80, 600).build();
        }).build();
    components::scrollView(ui, "stable").size(320, 200).reserveScrollbar().scrollbarGap(12).scrollbarWidth(8)
        .content([&](auto& content, float width, float) {
            ++compositions;
            content.rect("short").size(width, 60).build();
        }).build();
    ui.end();
    ui.layout(320, 200);
    require(compositions == 2 && near(ui.find("view.content")->frame.width, 300) &&
            ui.find("view")->scrollMaxOffset == 400 && near(ui.find("short")->frame.width, 300) &&
            !ui.find("stable.scroll"), "single declaration must preserve layout and scroll bounds");
}

void preciseVirtualListOffset() {
    core::dsl::Ui ui;
    eui::Signal<double> offset{319999799.5};
    std::string lastRow;
    ui.begin("precision");
    components::virtualList(ui, "list").size(320, 200).itemCount(10000000).rowHeight(32)
        .bind(offset).row([&](auto&, const auto& id, std::int64_t index, float, float) {
            if (index == 9999999) lastRow = id;
        }).build();
    ui.end();
    ui.layout(320, 200);
    auto* list = ui.find("precision.list");
    auto* content = ui.find("precision.list.window");
    const auto* row = ui.find(lastRow);
    require(list && list->scrollOffset == 319999799.5,
            "10-million-row virtual list loses subpixel scroll offset");
    require(content && content->scrollContentOrigin == 319999776.0,
            "virtual content origin does not stay on the nearest row boundary");
    require(row && row->frame.y == 192, "last row must use local coordinates");
    if (list && list->onPreciseScrollOffsetChanged) list->onPreciseScrollOffsetChanged(319999799.75);
    require(offset.get() == 319999799.75, "quarter pixel lost in callback");
    eui::Signal<float> regular{0};
    int observed = 0;
    ui.begin("rebound");
    components::virtualList(ui, "list").size(320, 200).itemCount(100).rowHeight(32)
        .bind(offset).bind(regular).onPreciseChange([&](double value) {
            require(regular.get() == value, "precise observer saw stale float binding");
            ++observed;
        }).build();
    ui.find("list")->onPreciseScrollOffsetChanged(42.5);
    require(observed == 1 && regular.get() == 42.5f && offset.get() == 319999799.75, "list rebind");
}

void compositionLifetime() {
    using namespace core::dsl;
    Runtime runtime;
    std::weak_ptr<int> previous;
    Ui* view = nullptr;
    int observed = -1;
    for (int generation = 0; generation < 5; ++generation) {
        const int count = generation == 2 ? 3 : 72;
        runtime.compose("page", 400, 200, [&](Ui& ui, const Screen&) {
            view = &ui;
            require(previous.expired(), "old callbacks survived into new composition");
            auto token = std::make_shared<int>(generation);
            previous = token;
            ui.stack("layer").position(11, 13).size(320, 180).content([&] {
                ui.scope("panel", [&] {
                    for (int i = 0; i < count; ++i) {
                        auto leaf = ui.rect("item." + std::to_string(i)).position(static_cast<float>(i), 2).size(8, 9);
                        if (i == 0) leaf.onClick([&, token] { observed = *token; });
                    }
                    ui.column("nested").size(80, 60).content([&] {
                        ui.text("label").size(60, 20).text("value");
                    });
                    require(ui.find("page.panel.item.0") == ui.find("item.0"), "qualified scope lookup");
                });
            });
        });
        auto* hit = view->find("panel.item.0");
        require(hit && hit->onClick && !view->find("panel.item.1")->onClick, "callback state leaked");
        if (hit && hit->onClick) hit->onClick();
        require(observed == generation && !previous.expired(), "new declaration did not own callback");
        require((view->find("panel.item.71") != nullptr) == (count == 72), "stale id after shrink");
        const auto frame = view->find("panel.item.2")->frame;
        require(frame.x == 13 && frame.y == 15 && frame.width == 8 && frame.height == 9 &&
                view->find("panel.label")->frame.x == 11, "mixed fixed and measured children");
    }
    bool caught = false;
    try {
        runtime.compose("page", 400, 200, [](Ui& ui, const Screen&) {
            ui.scope("aborted", [&] { ui.rect("same"); ui.rect("same"); });
        });
    } catch (const std::invalid_argument&) { caught = true; }
    require(caught && previous.expired(), "failed composition retained old resources");
    runtime.compose("page", 400, 200, [](Ui& ui, const Screen&) { ui.rect("same").size(10, 10); });
    require(view->find("page.same") && !view->find("aborted.same"), "failed scope was not cleared");
}

void localRootRecomposition() {
    core::dsl::Runtime runtime;
    int fixedBuilds = 0;
    core::dsl::Ui* page = nullptr;
    int value = 0;
    runtime.compose("local", 400, 200, [&](auto& ui, const auto&) {
        page = &ui;
        ui.stack("dynamic").size(100, 80).content([&] {
            ui.text("value").position(2, 2).size(90, 24).text("before").build();
        }).build();
        ui.stack("fixed").size(100, 80).content([&] {
            ++fixedBuilds;
            ui.rect("background").size(100, 80).build();
        }).build();
    });
    const bool accepted = runtime.recomposeRoot("local.dynamic", [&](auto& ui, const auto&) {
        ui.text("value").position(2, 2).size(90, 24).text("after").build();
        ++value;
    });
    require(accepted && value == 1, "local root composition callback did not run");
    require(fixedBuilds == 1, "local root recomposition rebuilt a sibling");
    page->requestRootUpdate("dynamic", [&](auto& ui, const auto&) {
        ui.rect("replacement").size(50, 50).build();
        ++value;
    });
    require(runtime.composeRequested() && runtime.applyRootUpdate() && page->find("replacement") &&
            !page->find("value") && value == 2 && fixedBuilds == 1, "queued local update");
    page->requestRootUpdate("dynamic", [](auto&, const auto&) {});
    page->requestRootUpdate("fixed", [](auto&, const auto&) {});
    require(!runtime.applyRootUpdate() && page->find("replacement"), "conflicting roots must fall back");

    runtime.compose("scoped", 400, 200, [&](auto& ui, const auto&) {
        ui.scope("right", [&] {
            ui.rect("field").position(180, 20).size(80, 30).focusable();
            ui.requestFocus("field");
        });
        ui.scope("left", [&] {
            ui.scope("inner", [&] {
                ui.stack("region").size(100, 80).reactiveContent([](auto& body) {
                    body.text("label").text("before");
                });
            });
        });
    });
    page->scope("left", [&] {
        const bool updated = runtime.recomposeRoot("inner.region", [](auto& ui, const auto&) {
            ui.text("label").text("after");
        });
        auto* label = page->find("inner.label");
        require(updated && label && label->text == "after", "local update duplicated the caller's scope");
    });
    require(page->find("left.inner.label") && !page->find("left.left.inner.label"), "scope was not restored");
    require(page->isFocused("right.field"), "scoped update cleared focus in another region");
}

void recycledRootClearsOldParent() {
    core::dsl::Runtime runtime;
    core::dsl::Ui* page = nullptr;
    runtime.compose("recycle-parent", 200, 100, [&](auto& ui, const auto&) {
        page = &ui;
        ui.stack("old-parent").disabled().content([&] {
            ui.rect("child").size(10, 10).focusable().build();
        }).build();
    });
    runtime.compose("recycle-parent", 200, 100, [&](auto& ui, const auto&) {
        ui.stack("replacement").size(20, 20).disabled().build();
        ui.rect("child").size(10, 10).focusable().build();
        ui.requestFocus("child");
    });
    require(page && page->isFocused("child"), "recycled root retained a disabled parent link");
}

void menu() {
    core::dsl::Ui ui;
    int called = 0;
    const auto compose = [&] {
        ui.begin("menu");
        auto disabled = components::ContextMenuItem("Unavailable", [&] { called += 100; }); disabled.enabled = false;
        components::menuBar(ui, "bar").screen(800, 600).menus({
            {"File", {{"Open", [&] { ++called; }}, components::ContextMenuItem::separatorItem(), disabled}},
            {"Edit", {{"Copy", [&] { called += 10; }}}}
        }).build();
        ui.end(); ui.layout(800, 600);
    };
    compose(); ui.find("bar.header.0")->onClick(); compose();
    auto* item = ui.find("bar.popup.0.level.0.item.0");
    require(item && !item->activateOnFocus, "menu navigation would activate actions");
    require(ui.find("bar.popup.0.level.0.item.2")->disabled, "disabled menu action is interactive");
    require(!ui.find("bar.popup.0.dismiss.top"), "outside dismiss covers menu bar");
    item->onKeyEvent({core::InputKey::Right, core::KeyAction::Press, {}}); compose();
    ui.find("bar.popup.1.level.0.item.0")->onClick(); compose();
    require(called == 10 && ui.find("bar.popup.1")->accessibleHidden, "menu switching/action/dismiss failed");
}
}

int main() {
    automaticComponents();
    reactiveSignals();
    reactiveFanout();
    compositionLifetime();
    bindingAndScope();
    recycledRootClearsOldParent();
    componentFocus();
    formAndPopup();
    sliderRange();
    componentLayout();
    sizing();
    knownScrollHeight();
    preciseVirtualListOffset();
    localRootRecomposition();
    menu();
    return failures ? 1 : 0;
}
