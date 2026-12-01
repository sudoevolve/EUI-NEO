#include "eui_neo.h"

#include "pages/overview.h"
#include "pages/workspace.h"
#include "pages/data_table.h"
#include "pages/text_input.h"
#include "pages/long_content.h"
#include "pages/plot_2d.h"
#include "pages/plot_3d.h"
#include "pages/interaction.h"
#include "pages/media.h"
#include "pages/services.h"
#include "pages/history.h"

#include <cstdlib>

namespace evolution {

struct Showcase {
    WorkspacePage workspace;
    DataPage data;
    TextPage editing;
    LongContentPage longContent;
    PlotPage plot;
    SpatialPage spatial;
    InteractionPage interaction;
    MediaPage media;
    ServicesPage services;
    HistoryPage history;
    int previousChapter = 0;

    void dispatch(eui::Ui& ui, int chapter, float width, float height);
    void resetCurrent();
    void leavePrevious();
    void shutdown();
};

Showcase& showcase();
void sidebar(eui::Ui& ui, float width, float height);
void stage(eui::Ui& ui, float width, float height);
void keyboard(const eui::KeyEvent& event);

} // namespace evolution

namespace app {

const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}
        .title("EUI-NEO / Evolution / 0.5.9 - 0.6.6")
        .pageId("evolution.showcase")
        .appId("org.eui.evolution")
        .logicalWindowSize(1600, 1000)
        .minWindowSize(1060, 720)
        .clearColor(evolution::transparentRequested() ? eui::Color{0, 0, 0, 0} : evolution::theme().background)
        .transparent(evolution::transparentRequested())
        .showDebugStatsInTitle(false)
        .showDebugOverlay(false)
        .onKeyEvent(evolution::keyboard)
        .onStart([] {
            evolution::presenter().go(evolution::environmentNumber("EUI_EVOLUTION_CHAPTER"));
            evolution::presenter().light = evolution::environmentNumber("EUI_EVOLUTION_LIGHT") != 0;
            evolution::presenter().recording = evolution::environmentNumber("EUI_EVOLUTION_RECORDING") != 0;
        })
        .onShutdown([] {
            evolution::showcase().shutdown();
        });
    return config;
}

void compose(eui::Ui& ui, const eui::Screen& screen) {
    using namespace evolution;
    showcase().leavePrevious();
    presenter().screenWidth = screen.width;
    presenter().screenHeight = screen.height;
    const float navigation = presenter().recording ? 0.f : 218.f;

    ui.stack("app")
        .size(screen.width, screen.height)
        .content([&] {
            ui.rect("app.background")
                .fill()
                .color(theme().background)
                .opacity(presenter().chapter == 7 && presenter().transparentCanvas ? 0.f : 1.f)
                .transition(motion())
                .build();

            ui.row("app.layout")
                .fill()
                .content([&] {
                    if (navigation > 0) {
                        sidebar(ui, navigation, screen.height);
                    }
                    stage(ui, screen.width - navigation, screen.height);
                })
                .build();
        })
        .build();

    const auto semantics = ui.accessibilityTree();
    presenter().semanticCount = semantics.size();
    presenter().focusedName = "尚未聚焦";
    for (const auto& node : semantics) {
        if (node.focused) {
            presenter().focusedName = node.name.empty() ? node.id : node.name;
        }
    }

    if (presenter().chapter == 1) {
        showcase().workspace.overlay(ui, screen);
    }
    if (presenter().chapter == 3) {
        showcase().editing.overlay(ui, screen);
    }
    if (presenter().entrance < 1) {
        ui.stack("app.entrance.clock")
            .size(0, 0)
            .onFrame([](float seconds) {
                presenter().entrance = std::min(1.f, presenter().entrance + seconds / .22f);
            })
            .build();
    }
}

} // namespace app

namespace evolution {

Showcase& showcase() {
    static Showcase value;
    return value;
}

void sidebar(eui::Ui& ui, float width, float height) {
    ui.stack("navigation")
        .size(width, height)
        .content([&] {
            ui.rect("navigation.surface")
                .fill()
                .color(theme().surface)
                .build();
            ui.rect("navigation.divider")
                .position(width - 1, 0)
                .size(1, height)
                .color(theme().border)
                .build();

            ui.column("navigation.content")
                .fill()
                .padding(18, 26)
                .gap(12)
                .content([&] {
                    text(ui, "navigation.brand", "EUI / NEO", width - 36, 38, 27, theme().text);
                    text(ui, "navigation.edition", "EVOLUTION SHOWCASE", width - 36, 20, 11, muted());
                    badge(ui, "navigation.range", "0.5.9 → 0.6.6", width - 36, theme().primary);
                    components::scrollView(ui, "navigation.scroll")
                        .size(width - 36, height - 244)
                        .theme(theme())
                        .content([&](eui::Ui& ui, float, float) {
                            ui.column("navigation.items")
                                .width(width - 52)
                                .height(eui::SizeValue::wrapContent())
                                .gap(7)
                                .content([&] {
                                    for (std::size_t i = 0; i < chapters.size(); ++i) {
                                        button(ui, "navigation.chapter." + std::to_string(i), chapters[i].name,
                                               width - 52, [i] {
                                            presenter().go(static_cast<int>(i));
                                        }, presenter().chapter == static_cast<int>(i), chapters[i].icon, 40);
                                    }
                                })
                                .build();
                        })
                        .build();
                    button(ui, "navigation.theme", presenter().light ? "切换深色主题" : "切换浅色主题", width - 36, [] {
                        presenter().light = !presenter().light;
                    }, false, presenter().light ? 0xf186 : 0xf185);
                    text(ui, "navigation.keys", "F6 / F7  切换章节", width - 36, 20, 12, muted());
                })
                .build();
        })
        .build();
}

void stage(eui::Ui& ui, float width, float height) {
    auto& state = presenter();
    const auto& chapter = chapters[state.chapter];
    const float inner = width - 56;
    const float notesHeight = state.notes ? 108.f : 0;
    const float viewportHeight = std::max(180.f, height - 244 - notesHeight);
    const float pageHeight = std::max(630.f, viewportHeight);

    ui.column("stage")
        .size(width, height)
        .padding(28)
        .gap(16)
        .content([&] {
            ui.row("stage.topline")
                .size(inner, 32)
                .gap(10)
                .content([&] {
                    text(ui, "stage.chapter", (state.chapter < 10 ? "0" : "") + std::to_string(state.chapter) + " / " + chapter.name,
                         std::max(100.f, inner - 520), 32, 13, muted());
                    badge(ui, "stage.version", chapter.versions, 204, theme().primary);
                    button(ui, "stage.notes", state.notes ? "收起提纲" : "讲解提纲", 100, [] {
                        presenter().notes = !presenter().notes;
                    }, false, 0, 32);
                    button(ui, "stage.record", state.recording ? "退出录制" : "录制模式", 100, [] {
                        presenter().recording = !presenter().recording;
                    }, state.recording, 0, 32);
                    button(ui, "stage.theme", state.light ? "深色" : "浅色", 76, [] {
                        presenter().light = !presenter().light;
                    }, false, 0, 32);
                })
                .build();

            ui.column("stage.heading")
                .size(inner, 78)
                .gap(5)
                .content([&] {
                    text(ui, "stage.title", chapter.title, inner, 44, 32, theme().text);
                    text(ui, "stage.subtitle", chapter.subtitle, inner, 27, 15, muted());
                })
                .build();

            components::scrollView(ui, "stage.viewport")
                .size(inner, viewportHeight)
                .theme(theme())
                .contentHeight(pageHeight)
                .content([&](eui::Ui& ui, float, float) {
                    ui.stack("stage.page")
                        .size(inner - 18, pageHeight)
                        .opacity(.4f + state.entrance * .6f)
                        .translate(0, (1 - state.entrance) * 10)
                        .content([&] {
                            for (int i = 0; i < static_cast<int>(chapters.size()); ++i) {
                                ui.loader("stage.chapter." + std::to_string(i))
                                    .active(state.chapter == i)
                                    .destroyOnHide()
                                    .content([&] {
                                        showcase().dispatch(ui, i, inner - 18, pageHeight);
                                    })
                                    .build();
                            }
                        })
                        .build();
                })
                .build();

            if (state.notes) {
                ui.column("stage.notes.body")
                    .size(inner, 92)
                    .gap(5)
                    .content([&] {
                        text(ui, "stage.notes.api", chapter.api, inner, 26, 14, theme().primary);
                        paragraph(ui, "stage.notes.cue", chapter.cue, inner, 60, 15, muted());
                    })
                    .build();
            }

            ui.row("stage.footer")
                .size(inner, 42)
                .gap(12)
                .content([&] {
                    button(ui, "stage.previous", "上一章", 100, [] {
                        presenter().go(presenter().chapter - 1);
                    }, false, 0xf104);
                    button(ui, "stage.next", "下一章", 116, [] {
                        presenter().go(presenter().chapter + 1);
                    }, true, 0xf105);
                    button(ui, "stage.reset", "重置本章", 114, [] {
                        showcase().resetCurrent();
                    }, false, 0xf2ea);
                    text(ui, "stage.status", state.notice.empty() ? "F1 提纲   ·   F8 录制   ·   F9 主题" : state.notice,
                         std::max(80.f, inner - 366), 42, 13, state.notice.empty() ? muted() : cyan());
                })
                .build();
        })
        .build();
}

void Showcase::dispatch(eui::Ui& ui, int chapter, float width, float height) {
    switch (chapter) {
    case 0: overview(ui, width, height); break;
    case 1: workspace.compose(ui, width, height); break;
    case 2: data.compose(ui, width, height); break;
    case 3: editing.compose(ui, width, height); break;
    case 4: longContent.compose(ui, width, height); break;
    case 5: plot.compose(ui, width, height); break;
    case 6: spatial.compose(ui, width, height); break;
    case 7: interaction.compose(ui, width, height); break;
    case 8: media.compose(ui, width, height); break;
    case 9: services.compose(ui, width, height); break;
    case 10: history.compose(ui, width, height); break;
    }
}

void Showcase::leavePrevious() {
    if (previousChapter == presenter().chapter) {
        return;
    }
    if (previousChapter == 8) {
        media.pause();
    }
    if (previousChapter == 2) {
        data.playing = false;
    }
#if defined(SHOWCASE_HAS_PLOT)
    if (previousChapter == 5) {
        plot.live = false;
    }
#endif
#if defined(SHOWCASE_HAS_KEYBOARD)
    editing.keyboard.hide();
#endif
    workspace.modal = false;
    workspace.dateOpen = false;
    workspace.timeOpen = false;
    workspace.colorOpen = false;
    previousChapter = presenter().chapter;
}

void Showcase::resetCurrent() {
    switch (presenter().chapter) {
    case 1:
        workspace = WorkspacePage{};
        break;
    case 2:
        data.filter.clear();
        data.selected.clear();
        data.lastRow = -1;
        data.view = 0;
        data.playing = false;
        data.showPeaks = true;
        if (data.samples) {
            data.updateSignal();
        }
        break;
    case 3:
        editing.summary = TextPage{}.summary;
        editing.editor = TextPage{}.editor;
        editing.password = TextPage{}.password;
        editing.sampleWidth = 250;
        editing.history = 1;
        editing.keyboardRequested = false;
#if defined(SHOWCASE_HAS_KEYBOARD)
        editing.keyboard.hide();
#endif
        break;
    case 4:
        longContent.mode = 0;
        longContent.offset = 0;
        longContent.selected = -1;
        break;
    case 5:
#if defined(SHOWCASE_HAS_PLOT)
        plot.reset();
#endif
        break;
    case 6:
#if defined(SHOWCASE_HAS_PLOT)
        spatial.mode = 0;
        spatial.parameter = .35f;
        spatial.turbo = true;
        spatial.previousMode = -1;
        spatial.dirty = true;
        if (spatial.viewport) {
            spatial.viewport->resetView();
        }
#endif
        break;
    case 7:
        interaction = InteractionPage{};
        break;
    case 8:
        media.pause();
        media.audio.stop();
        media.mode = 0;
        media.tone = .4f;
        media.sequence = 0;
        break;
    case 9:
        core::async::cancel("evolution.work");
        core::async::cancel("evolution.network");
        services.log.clear();
        services.current = "尚未提交任务";
        services.progress = std::make_shared<std::atomic<int>>(0);
        break;
    case 10:
        history.selected = 7;
        history.loaded = -1;
        break;
    default:
        break;
    }
    ++presenter().reset;
    presenter().notice = "已重置本章。";
}

void Showcase::shutdown() {
    media.pause();
    media.audio.unload();
    plot.shutdown();
    spatial.shutdown();
#if defined(SHOWCASE_HAS_SERIAL)
    services.serial.close();
#endif
}

void keyboard(const eui::KeyEvent& event) {
    if (event.action != eui::KeyAction::Press) {
        return;
    }
    auto& state = presenter();
    if (event.key == eui::InputKey::F6 || (event.modifiers.control && event.key == eui::InputKey::Left)) {
        state.go(state.chapter - 1);
    } else if (event.key == eui::InputKey::F7 || (event.modifiers.control && event.key == eui::InputKey::Right)) {
        state.go(state.chapter + 1);
    } else if (event.key == eui::InputKey::F1) {
        state.notes = !state.notes;
    } else if (event.key == eui::InputKey::F8) {
        state.recording = !state.recording;
    } else if (event.key == eui::InputKey::F9) {
        state.light = !state.light;
    } else if (event.key == eui::InputKey::F5) {
        showcase().resetCurrent();
    }
}

} // namespace evolution
