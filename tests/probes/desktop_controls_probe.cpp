#include "components/dropdown.h"
#include "components/checkbox.h"
#include "components/slider.h"
#include "components/menubar.h"
#include "components/datatable.h"
#include "components/input.h"
#include "components/scrollview.h"
#include "core/dsl_runtime.h"

#if defined(EUI_RENDER_BACKEND_OPENGL)
#include <glad/glad.h>
#endif
#if defined(EUI_WINDOW_BACKEND_SDL2)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#if defined(EUI_RENDER_BACKEND_VULKAN)
#include <SDL_vulkan.h>
#endif
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

#include <iostream>

int main() {
    core::render::initializeRenderBackendLoader();
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
#else
    if (!glfwInit()) return 1;
#endif
    core::window::WindowCreateRequest request;
    request.visible = false; request.width = 800; request.height = 600;
    request.renderApi = core::render::windowRenderApi();
    auto window = core::window::createWindow(request);
    auto backend = core::render::createRenderBackend(window);
    if (!window || !backend || !backend->initialize()) return 1;
    int failures = 0;
    const auto require = [&](bool value, const char* message) {
        if (!value) { std::cerr << message << '\n'; ++failures; }
    };
    {
        core::render::ScopedRenderBackend scope(*backend);
        core::dsl::Runtime runtime;
        runtime.initialize(window);
        eui::Signal<bool> open{false};
        eui::Signal<int> choice{0};
        eui::Signal<float> value{10};
        int outsideClicks = 0;
        eui::Signal<std::string> text;
        core::dsl::Ui* current = nullptr;
        int w = 0, h = 0;
#if defined(EUI_WINDOW_BACKEND_SDL2)
#if defined(EUI_RENDER_BACKEND_VULKAN)
        SDL_Vulkan_GetDrawableSize(static_cast<SDL_Window*>(window), &w, &h);
#else
        SDL_GL_GetDrawableSize(static_cast<SDL_Window*>(window), &w, &h);
#endif
#else
        glfwGetFramebufferSize(static_cast<GLFWwindow*>(window), &w, &h);
#endif
        for (float scale : {1.f, 1.5f, 2.f}) {
            const auto compose = [&] {
                runtime.compose("popup", w / scale, h / scale, [&](auto& ui, const auto& screen) {
                    current = &ui;
                    ui.stack("root").size(screen.width, screen.height).content([&] {
                        ui.stack("wrap").position(20, 20).size(200, 28).zIndex(73).content([&] {
                            components::dropdown(ui, "choice").size(200, 28).items({"System", "HTTP"})
                                .theme(components::theme::light()).bind(choice).bindOpen(open).transition(core::Transition::make(0)).build();
                        }).build();
                        ui.rect("later").position(20, 65).size(200, 90).zIndex(73).color({1, 0, 0, 1}).build();
                        ui.rect("outside").position(250, 160).size(100, 28).onClick([&] { ++outsideClicks; }).build();
                        components::input(ui, "outside.input").position(250, 195).size(100, 28).bind(text).build();
                        components::slider(ui, "range").position(20, 220).size(200, 28).range(10, 110).step(5).bind(value).build();
                    }).build();
                });
            };
            const auto render = [&] {
                runtime.update(window, 0, 1, scale);
                backend->beginFrame({window, core::window::nativeWindowInfo(window), w, h, scale});
                runtime.render(w, h, scale, {0, 0, 0, 1});
#if defined(EUI_RENDER_BACKEND_OPENGL)
                unsigned char pixel[4]{};
                glReadPixels(static_cast<int>(210 * scale), h - static_cast<int>(75 * scale), 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
                if (open.get()) require(pixel[0] > 230 && pixel[1] > 230 && pixel[2] > 230, "later field paints through open dropdown");
                else require(pixel[0] > 230 && pixel[1] < 30 && pixel[2] < 30, "closed dropdown leaves visible popup pixels");
#endif
                backend->present();
            };
            const auto click = [&](float x, float y) {
                core::queuePointerButton(window, x * scale, y * scale, core::PointerButton::Left, core::PointerAction::Press, {});
                runtime.update(window, 0, 1, scale);
                core::queuePointerButton(window, x * scale, y * scale, core::PointerButton::Left, core::PointerAction::Release, {});
                runtime.update(window, 0, 1, scale);
            };
            compose(); render();
            click(40, 30); require(open.get(), "field click did not open dropdown");
            compose(); render();
            const int before = outsideClicks;
            click(270, 175);
            require(!open.get() && outsideClicks == before + 1, "outside click must close dropdown and activate its target");
            compose(); render();
            click(40, 30); compose(); render();
            click(270, 205); compose(); render();
            require(!open.get() && current->isFocused("outside.input.hit") && current->isFocused("outside.input"),
                    "closing dropdown stole outside input focus");
            const auto textLength = text.get().size();
            core::queueTextInput(window, "x");
            runtime.update(window, 0, 1, scale); compose();
            require(text.get().size() == textLength + 1, "outside input cannot type after closing dropdown");
            click(40, 30); compose(); render();
            click(40, 112);
            require(choice.get() == 1 && !open.get(), "popup option outside field bounds did not receive click");
            compose(); render();
            click(94, 234);
            require(value.get() >= 45 && value.get() <= 50, "pointer range conversion/step failed");
            const float ticks = (value.get() - 10) / 5;
            require(std::fabs(ticks - std::round(ticks)) < .001f, "pointer value not snapped");
        }
        eui::Signal<bool> enabled{false};
        int observations = 0;
        int localBuilds = 0;
        int siblingBuilds = 0;
        std::function<void(core::dsl::Ui&, const core::dsl::Screen&)> controls;
        controls = [&](auto& ui, const auto&) {
            ++localBuilds;
            components::checkbox(ui, "check").size(160, 32).bind(enabled).onChange([&](bool next) {
                ++observations;
                require(next == enabled.get(), "checkbox observer sees stale value");
                ui.requestRootUpdate("controls", controls);
            }).build();
        };
        const auto page = [&](auto& ui, const auto& screen) {
            current = &ui;
            ui.stack("controls").size(200, 80).content([&] { controls(ui, screen); }).build();
            ui.stack("sibling").position(240, 0).size(240, 80).content([&] {
                ++siblingBuilds;
                components::input(ui, "email").size(200, 32).build();
            }).build();
            if (siblingBuilds == 1) ui.requestFocus("email");
        };
        runtime.compose("binding", 800, 600, page);
        require(current->isFocused("email.hit"), "public input id failed to request focus");
        // Consume the follow-up composition required by the initial focus change.
        runtime.compose("binding", 800, 600, page);
        runtime.update(window, 0, 1, 1);
        core::queuePointerButton(window, 10, 15, core::PointerButton::Left, core::PointerAction::Press, {});
        runtime.update(window, 0, 1, 1);
        if (runtime.composeRequested()) runtime.compose("binding", 800, 600, page);
        const auto initialBuilds = siblingBuilds;
        core::queuePointerButton(window, 10, 15, core::PointerButton::Left, core::PointerAction::Release, {});
        runtime.update(window, 0, 1, 1);
        require(enabled.get() && observations == 1, "click did not update signal exactly once");
        require(runtime.applyRootUpdate() && localBuilds == initialBuilds + 1 && siblingBuilds == initialBuilds,
                "input did not recompose one root");
        runtime.update(window, 0, 1, 1);
        int pickerClicks = 0;
        float inspectOffset = 0;
        std::string picked;
        eui::Signal<bool> visible{true};
        const auto inspect = [&] {
            runtime.compose("inspect", 800, 600, [&](auto& ui, const auto&) {
                current = &ui;
                ui.enableLayoutInspector([&](const std::string& id) {
                    picked = id;
                    return "// source of " + id;
                });
                ui.stack("box").size(320, 200).padding(6).content([&] {
                    if (visible.get())
                        components::checkbox(ui, "check").size(140, 36).margin(4)
                            .onChange([&](bool) { ++pickerClicks; });
                });
                components::scrollView(ui, "viewport").y(220).size(280, 100)
                    .offset(inspectOffset).onChange([&](float value) { inspectOffset = value; })
                    .contentHeight(400).content([](core::dsl::Ui& body) {
                        body.column("samples").size(200, 120).content([&] {
                            body.text("heading").size(200, 60).text("Heading");
                            body.text("single").size(200, 60).text("Single line");
                        });
                        components::checkbox(body, "scrolled").size(160, 36);
                    });
            });
        };
        int appF12 = 0;
        runtime.setKeyEventHandler([&](const core::KeyEvent& event) {
            if (event.key == core::InputKey::F12) ++appF12;
        });
        const auto pressF12 = [&] {
            core::queueKeyInput(window, {core::InputKey::F12, core::KeyAction::Press, {}});
            runtime.update(window, 0, 1, 1);
        };
        inspect();
        current->openLayoutInspector();
        require(!current->layoutInspectorOpen(), "source callbacks must not override the default");
        pressF12();
        require(appF12 == 1 && !current->layoutInspectorOpen(), "default F12 must reach the app");
        runtime.setLayoutInspectorEnabled(true);
        inspect();
        runtime.update(window, 0, 1, 1);
        pressF12();
        require(appF12 == 1 && runtime.composeRequested() && current->layoutInspectorOpen(),
                "enabled inspector must handle F12");
        inspect();
        const auto select = [&](float x, float y) {
            core::queuePointerButton(window, x, y, core::PointerButton::Left, core::PointerAction::Press, {});
            core::queuePointerButton(window, x, y, core::PointerButton::Left, core::PointerAction::Release, {});
            runtime.update(window, 0, 1, 1);
            inspect();
        };
        const auto box = current->find("check")->frame;
        select(box.x+10, box.y+15);
        const auto* selection = current->inspectedElement();
        require(selection && selection->id == "inspect.check" && selection->margin.left == 4 &&
                selection->bounds.width == 140 && picked == selection->id && pickerClicks == 0 &&
                current->find("__euiInspector.copy"), "inspector must pick a component without activating it");
        if (auto* parent = current->find("__euiInspector.parent")) {
            select(parent->frame.x+8, parent->frame.y+8);
            selection = current->inspectedElement();
            require(selection && selection->id == "inspect.box" && selection->padding.right == 6, "inspector parent selection");
        } else require(false, "no parent picker");
        select(40, 245);
        selection = current->inspectedElement();
        require(selection && selection->id == "inspect.heading" && selection->bounds.height == 60 &&
                picked == selection->id, "viewport swallowed a nested text node");
        select(40, 295);
        selection = current->inspectedElement();
        require(selection && selection->id == "inspect.single" && picked == selection->id,
                "adjacent text rows must be individually selectable");
        const auto chooseLevel = [&](const char* action) {
            const auto* control = current->find(std::string("__euiInspector.") + action);
            if (control) select(control->frame.x+8, control->frame.y+8);
            const auto* node = current->inspectedElement();
            return node ? node->id : std::string{};
        };
        require(chooseLevel("parent") == "inspect.samples" &&
                chooseLevel("parent") == "inspect.viewport.content" &&
                chooseLevel("parent") == "inspect.viewport" &&
                chooseLevel("child") == "inspect.viewport.content", "viewport ancestry was lost");
        core::queuePointerMotion(window, 60, 520, {}, {});
        core::queueTouchScrollInput(window, 0, -160);
        runtime.update(window, 0, 1, 2);
        require(inspectOffset == 80, "inspector blocked viewport scrolling at 2x DPI");
        inspect();
        core::queuePointerButton(window, 60, 460, core::PointerButton::Left, core::PointerAction::Press, {});
        core::queuePointerButton(window, 60, 460, core::PointerButton::Left, core::PointerAction::Release, {});
        runtime.update(window, 0, 1, 2);
        selection = current->inspectedElement();
        require(selection && selection->id == "inspect.single" && selection->bounds.y == 200,
                "partially clipped text lost scroll transform or DPI conversion");
        inspect();
        core::queuePointerButton(window, 60, 550, core::PointerButton::Left, core::PointerAction::Press, {});
        core::queuePointerButton(window, 60, 550, core::PointerButton::Left, core::PointerAction::Release, {});
        runtime.update(window, 0, 1, 2);
        selection = current->inspectedElement();
        require(selection && selection->id == "inspect.scrolled" && selection->bounds.width == 160 &&
                selection->bounds.y == 260, "inspector lost scroll transform or DPI conversion");
        inspect();
        core::queueKeyInput(window, {core::InputKey::Escape, core::KeyAction::Press, {}});
        runtime.update(window, 0, 1, 1);
        inspect();
        require(!current->layoutInspectorOpen() && !current->find("__euiInspector"), "escape must dismiss inspector");
        runtime.update(window, 0, 1, 1);
        visible = false;
        require(runtime.composeRequested() && core::platform::consumeFrameRequest(), "external assignment failed to wake window");
        inspect();
        require(!current->find("check"), "signal did not remove component");
        pressF12();
        inspect();
        runtime.setLayoutInspectorEnabled(false);
        inspect();
        pressF12();
        require(appF12 == 2 && !current->layoutInspectorOpen() && !current->find("__euiInspector"),
                "disabling the inspector must clear the overlay and restore F12");
        runtime.setKeyEventHandler({});
        int menuActions = 0;
        const auto menu = [&] {
            runtime.compose("keyboard", 800, 600, [&](auto& ui, const auto&) {
                current = &ui;
                auto disabled = components::ContextMenuItem("Disabled"); disabled.enabled = false;
                components::menuBar(ui, "bar").screen(800, 600).menus({
                    {"File", {{"Open", [&] { ++menuActions; }}, disabled, components::ContextMenuItem::separatorItem(),
                        {"Submenu", std::vector<components::ContextMenuItem>{{"Nested", [&] { menuActions += 10; }}}}}},
                    {"Edit", {{"Copy", [&] { menuActions += 100; }}}}
                }).build();
            });
        };
        const auto key = [&](core::InputKey code) {
            core::queueKeyInput(window, {code, core::KeyAction::Press, {}});
            runtime.update(window, 0, 1, 1); menu();
        };
        menu(); key(core::InputKey::Tab); key(core::InputKey::Enter);
        require(current->isFocused("bar.popup.0.level.0.item.0"), "opening menu did not focus first action");
        key(core::InputKey::Down);
        require(menuActions == 0 && current->isFocused("bar.popup.0.level.0.item.3"), "menu arrows activate an action or fail to skip disabled items");
        key(core::InputKey::Right);
        require(current->isFocused("bar.popup.0.level.1.item.0"), "submenu keyboard focus did not enter child");
        key(core::InputKey::Left);
        require(current->isFocused("bar.popup.0.level.0.item.3"), "submenu keyboard focus did not return to parent");
        key(core::InputKey::Right); key(core::InputKey::Enter);
        require(menuActions == 10 && current->find("bar.popup.0")->accessibleHidden, "nested action did not close menu");

        auto rows = std::make_shared<components::DataTableRows>(components::DataTableRows{{"A"}, {"B"}, {"C"}});
        std::uint64_t revision = 0;
        eui::Signal<std::vector<std::string>> selected;
        const auto table = [&] {
            runtime.compose("selection", 800, 600, [&](auto& ui, const auto&) {
                current = &ui;
                components::dataTable(ui, "table").size(500, 250).columns({"Name"}).data(rows, revision)
                    .rowKey([rows](std::size_t row) { return (*rows)[row][0]; })
                    .sortable(false).resizable(false).bindSelection(selected).build();
            });
        };
        const auto tableKey = [&](core::InputKey code) {
            core::queueKeyInput(window, {code, core::KeyAction::Press, {}});
            runtime.update(window, 0, 1, 1); table();
        };
        table(); tableKey(core::InputKey::Tab); tableKey(core::InputKey::Space);
        require(selected.get() == std::vector<std::string>{"A"}, "table keyboard initial selection");
        tableKey(core::InputKey::Down); tableKey(core::InputKey::Down);
        require(selected.get() == std::vector<std::string>{"C"}, "table keyboard repeated movement");
        require(current->isFocused("table.rows.C.bg"), "table focus did not move with selection");
        require(current->find("table.rows.C.bg.focusRing") != nullptr &&
                current->find("table.rows.B.bg.focusRing") == nullptr, "requested keyboard focus ring did not follow selection");
        tableKey(core::InputKey::Tab); tableKey(core::InputKey::Space);
        require(selected.get() == std::vector<std::string>{"A"}, "table keyboard selection did not follow Tab focus");
        std::swap((*rows)[0], (*rows)[1]); ++revision; table();
        require(current->isFocused("table.rows.A.bg"), "table focus did not follow business key after reorder");
        tableKey(core::InputKey::Down);
        require(selected.get() == std::vector<std::string>{"C"}, "table navigation after reorder used stale view index");

        for (int i = 3; i < 100; ++i) rows->push_back({std::to_string(i)});
        ++revision; table();
        core::queuePointerMotion(window, 100, 100, {}, {});
        core::queueScrollInput(window, 0, -20);
        // 滚轮先施加速度，再由非零帧时间推进惯性滚动。
        for (int frame = 0; frame < 120; ++frame) {
            runtime.update(window, 1.f / 60.f, 1, 1); table();
        }
        const float scrolledOffset = current->state<components::table_detail::State>("table.tableState").offset;
        require(scrolledOffset > 500 && !current->find("table.rows.C.bg"), "table scroll did not recycle the focused row");
        bool rowFocused = false;
        for (const auto& node : current->accessibilityTree()) {
            if (node.role == core::AccessibleRole::ListItem && node.focused) rowFocused = true;
        }
        require(!rowFocused, "virtual slot reuse transferred focus to a different business row");
        tableKey(core::InputKey::Space);
        require(selected.get() == std::vector<std::string>{"C"} &&
                current->state<components::table_detail::State>("table.tableState").offset == scrolledOffset,
                "Space after scrolling changed a stale row or jumped the viewport");
        core::queuePointerButton(window, 20, 80, core::PointerButton::Left, core::PointerAction::Press, {});
        core::queuePointerButton(window, 20, 80, core::PointerButton::Left, core::PointerAction::Release, {});
        runtime.update(window, 0, 1, 1); table();
        const auto clicked = selected.get();
        require(clicked.size() == 1 && clicked.front() != "C", "visible row click after scroll failed");
        if (clicked.size() == 1 && clicked.front() != "C") {
            const auto row = std::find_if(rows->begin(), rows->end(), [&](const auto& item) { return item[0] == clicked.front(); });
            const bool hasNext = row != rows->end() && row + 1 != rows->end();
            require(hasNext, "clicked row has no following business row");
            tableKey(core::InputKey::Down);
            require(hasNext && selected.get() == std::vector<std::string>{(*(row + 1))[0]},
                    "keyboard movement after scrolling did not follow the clicked business row");
        }

        for (bool overflow : {false, true}) {
            for (bool touch : {false, true}) {
                float outerOffset = 0;
                const std::string prefix = std::string("nested.") + (overflow ? "long" : "short") + (touch ? ".touch" : ".wheel");
                auto nestedRows = std::make_shared<components::DataTableRows>();
                for (int i = 0; i < (overflow ? 40 : 4); ++i) nestedRows->push_back({std::to_string(i)});
                const auto nested = [&] {
                    runtime.compose(prefix, 800, 600, [&](auto& ui, const auto&) {
                        current = &ui;
                        components::scrollView(ui, "outer").size(500, 250).contentHeight(800)
                            .offset(outerOffset).onChange([&](float offset) { outerOffset = offset; })
                            .content([&](auto& content, float, float) {
                                components::dataTable(content, "nestedTable").size(400, 200)
                                    .columns({"Name"}).data(nestedRows).build();
                            }).build();
                    });
                };
                nested();
                runtime.update(window, 0, 1, 1);
                core::queuePointerMotion(window, 100, 100, {}, {});
                if (touch) core::queueTouchScrollInput(window, 0, -60);
                else core::queueScrollInput(window, 0, -2);
                for (int frame = 0; frame < 60; ++frame) {
                    runtime.update(window, 1.f / 60.f, 1, 1);
                    nested();
                }
                const float tableOffset = current->state<components::table_detail::State>("nestedTable.tableState").offset;
                require(overflow ? tableOffset > 0 && outerOffset == 0 : outerOffset > 0 && tableOffset == 0,
                        "nested table did not route scrolling to the scrollable viewport");
            }
        }
        // A wide interactive parent builds a spatial index. Hover must leave
        // the previous target, capture must survive a move, and reused IDs
        // must never dispatch callbacks from a previous composition.
        int entered = -1, exited = -1, activated = -1, frameTicks = 0, outside = 0, menus = 0;
        const auto gridContent = [&](auto& ui, int generation, int cells, bool moved) {
            for (int i = 0; i < cells; ++i) {
                const int key = generation * 1000 + i;
                ui.rect("cell." + std::to_string(i)).position(moved && i == 0 ? 730.f : i % 16 * 45.f, i / 16 * 40.f)
                    .size(40, 35).onHover([&, key](bool hovered) { (hovered ? entered : exited) = key; })
                    .dragThreshold(4).onContextMenu([&](const auto&, const auto&) { ++menus; })
                    .onClick([&, key] { activated = key; });
            }
            ui.rect("ticker").position(750, 450).size(20, 20)
                .onOutsidePress([&] { ++outside; }).onFrame([&](float) { ++frameTicks; });
        };
        const auto grid = [&](int generation, int cells) {
            runtime.compose("grid", 800, 600, [&](auto& ui, const auto&) {
                current = &ui;
                ui.stack("grid").size(800, 600).content([&] { gridContent(ui, generation, cells, false); });
            });
            runtime.update(window, 0, 1, 1);
        };
        const auto motion = [&](int cell, bool down = false) {
            core::PointerButtons buttons;
            buttons.set(core::PointerButton::Left, down);
            core::queuePointerMotion(window, cell % 16 * 45 + 5, cell / 16 * 40 + 5, buttons, {});
            runtime.update(window, 1.f / 120, 1, 1);
        };
        grid(0, 160);
        for (int i = 0; i < 80; ++i) motion(i);
        require(entered == 79 && exited == 78 && frameTicks == 81, "idle leaves missed hover or frame callbacks");
        const auto button = [&](int cell, core::PointerAction action) {
            core::queuePointerButton(window, cell % 16 * 45 + 5, cell / 16 * 40 + 5,
                                     core::PointerButton::Left, action, {});
            runtime.update(window, 1.f / 120, 1, 1);
        };
        button(79, core::PointerAction::Press);
        motion(7, true);
        button(7, core::PointerAction::Release);
        require(activated == -1 && outside == 1, "captured drag clicked another cell");
        grid(1, 3);
        grid(2, 160);
        motion(0);
        motion(6);
        button(6, core::PointerAction::Press);
        button(6, core::PointerAction::Release);
        require(activated == 2006 && outside == 2, "stale grid handler after shrinking and growing");
        // Leave the cell by less than the threshold, then drag away and back.
        // The intermediate move still belongs to the pending context menu.
        const auto right = [&](core::PointerAction action) {
            core::queuePointerButton(window, 39, 5, core::PointerButton::Right, action, {});
            runtime.update(window, 1.f / 120, 1, 1);
        };
        right(core::PointerAction::Press);
        core::PointerButtons held;
        held.set(core::PointerButton::Right, true);
        for (int x : {41, 90, 39}) {
            core::queuePointerMotion(window, x, 5, held, {});
            runtime.update(window, 1.f / 120, 1, 1);
        }
        right(core::PointerAction::Release);
        require(menus == 0, "drag leaving the grid cell opened a context menu");
        right(core::PointerAction::Press);
        right(core::PointerAction::Release);
        require(menus == 1, "right click did not open a context menu");
        require(runtime.recomposeRoot("grid", [&](auto& ui, const auto&) { gridContent(ui, 3, 160, true); }),
                "grid local update failed");
        for (auto action : {core::PointerAction::Press, core::PointerAction::Release}) {
            core::queuePointerButton(window, 735, 5, core::PointerButton::Left, action, {});
            runtime.update(window, 1.f / 120, 1, 1);
        }
        require(activated == 3000, "first press after a local move used the previous spatial index");
        motion(8);
        motion(9);
        int lateTicks = 0;
        current->find("cell.2")->onFrame = [&](float) { ++lateTicks; };
        motion(10);
        require(lateTicks == 1, "cached cell skipped a newly attached frame callback");

        // Removing a transition from the declaration does not cancel an
        // in-flight animation to the same target. Keep ticking it off pointer.
        const auto fade = [&](float opacity, core::Transition transition) {
            runtime.compose("fade", 800, 600, [&](auto& ui, const auto&) {
                ui.rect("panel").position(100, 100).size(40, 35).opacity(opacity).transition(transition);
            });
            runtime.update(window, .05f, 1, 1);
        };
        fade(1.f, core::Transition::none());
        fade(.2f, core::Transition::make(1.f, core::Ease::Linear));
        fade(.2f, core::Transition::none());
        runtime.update(window, .05f, 1, 1);
        require(runtime.isAnimating(), "static subtree interrupted an active transition");
        runtime.update(window, 1.f, 1, 1);
        require(!runtime.isAnimating(), "transition did not finish");

        // The controls below are in a different root from their bindings.
        // Moving the sources must also move their hit regions without a
        // composition of the controls themselves.
        const auto sources = [](auto& ui, float value) {
            ui.rect("track").size(120, 20).sliderState("track", value, 120, 20);
            ui.rect("viewport").size(20, 120).scrollState("viewport", 100 * value, 100);
        };
        int knobClicks = 0, thumbClicks = 0;
        runtime.compose("linked", 800, 600, [&](auto& ui, const auto&) {
            ui.stack("source").size(120, 120).content([&] { sources(ui, 0.f); });
            ui.stack("controls").size(800, 600).content([&] {
                ui.rect("knob").position(100, 200).size(20, 20).sliderKnobFrom("track")
                    .transformedHitTest().onClick([&] { ++knobClicks; });
                ui.rect("thumb").position(300, 200).size(20, 20).scrollThumbFrom("viewport", 100)
                    .transformedHitTest().onClick([&] { ++thumbClicks; });
            });
        });
        runtime.update(window, 0, 1, 1);
        require(runtime.recomposeRoot("source", [&](auto& ui, const auto&) { sources(ui, 1.f); }),
                "source local update failed");
        runtime.update(window, 0, 1, 1);
        for (auto p : {core::Vec2{210, 210}, core::Vec2{310, 310}}) {
            for (auto action : {core::PointerAction::Press, core::PointerAction::Release}) {
                core::queuePointerButton(window, p.x, p.y, core::PointerButton::Left, action, {});
                runtime.update(window, 1.f / 120, 1, 1);
            }
        }
        require(knobClicks == 1 && thumbClicks == 1, "idle controls ignored changed slider or scroll bindings");
        runtime.shutdown();
    }
    backend.reset();
    core::releaseInputQueue(window);
    core::window::destroyWindow(window);
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_Quit();
#else
    glfwTerminate();
#endif
    return failures ? 1 : 0;
}
