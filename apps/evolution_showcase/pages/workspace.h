#pragma once

#include "components/stage.h"

namespace evolution {

struct WorkspacePage {
    std::string draftName = "光谱采集工作站";
    std::string savedName = draftName;
    int rate = 1;
    int savedRate = rate;
    bool streaming = true;
    bool savedStreaming = streaming;
    bool modal = false;
    int applied = 0;
    float level = 110;
    bool dateOpen = false;
    bool timeOpen = false;
    bool colorOpen = false;
    int year = 2026;
    int month = 12;
    int day = 1;
    int hour = 14;
    int minute = 30;
    eui::Color projectColor = components::theme::defaultPrimary();

    void apply() {
        savedName = draftName;
        savedRate = rate;
        savedStreaming = streaming;
        ++applied;
        presenter().notice = "草稿已应用，预览与已保存状态同步。";
    }

    void revert() {
        draftName = savedName;
        rate = savedRate;
        streaming = savedStreaming;
    }

    void compose(eui::Ui& ui, float width, float height) {
        const float left = width * .57f;
        const float right = width - left - 20;
        const bool changed = draftName != savedName || rate != savedRate || streaming != savedStreaming;

        ui.column("workspace")
            .size(width, height)
            .gap(18)
            .content([&] {
                components::menuBar(ui, "workspace.menu")
                    .height(38)
                    .screen(width, height)
                    .theme(theme())
                    .menus({
                        {"项目", {
                            {"应用草稿", [this] {
                                apply();
                            }},
                            {"撤销修改", [this] {
                                revert();
                            }},
                            {"关于此工作台", [this] {
                                modal = true;
                            }}
                        }},
                        {"窗口", {
                            {"新建预览窗口", [this] {
                                openPreview();
                            }}
                        }}
                    })
                    .build();

                ui.row("workspace.columns")
                    .size(width, height - 56)
                    .gap(20)
                    .content([&] {
                        panel(ui, "workspace.form.panel", left, height - 56, [&] {
                            section(ui, "workspace.form.heading", "采集项目", "改动先进入草稿，应用之后才影响右侧预览。", left - 44);
                            badge(ui, "workspace.draft", changed ? "未保存的修改" : "已与保存状态同步", 160,
                                  changed ? eui::Color("#FDBA74") : eui::Color("#86EFAC"));

                            components::form(ui, "workspace.form")
                                .width(left - 44)
                                .theme(theme())
                                .labelWidth(88)
                                .controlHeight(46)
                                .gap(18)
                                .padding(0)
                                .row("name", "项目名称", [this](eui::Ui& formUi, float w, float h) {
                                    components::input(formUi, "workspace.name")
                                        .size(w, h)
                                        .theme(theme())
                                        .value(draftName)
                                        .accessibleName("项目名称")
                                        .onChange([this](const std::string& value) {
                                            draftName = value;
                                        })
                                        .build();
                                })
                                .row("rate", "采样速率", [this](eui::Ui& formUi, float w, float h) {
                                    components::dropdown(formUi, "workspace.rate")
                                        .size(w, h)
                                        .theme(theme())
                                        .items({"100 Hz", "1,000 Hz", "10,000 Hz"})
                                        .selected(rate)
                                        .onChange([this](int value) {
                                            rate = value;
                                        })
                                        .build();
                                })
                                .row("live", "实时预览", [this](eui::Ui& formUi, float w, float h) {
                                    components::toggleSwitch(formUi, "workspace.live")
                                        .size(w, h)
                                        .theme(theme())
                                        .checked(streaming)
                                        .text("启用信号预览")
                                        .onChange([this](bool value) {
                                            streaming = value;
                                        })
                                        .build();
                                })
                                .build();

                            ui.row("workspace.actions")
                                .size(left - 44, 42)
                                .gap(12)
                                .content([&] {
                                    button(ui, "workspace.apply", "应用修改", 132, [this] {
                                        apply();
                                    }, true, 0xf00c);
                                    button(ui, "workspace.revert", "撤销", 90, [this] {
                                        revert();
                                    });
                                })
                                .build();

                            text(ui, "workspace.step.label", "业务刻度 / " + number(level, 0) + "  ·  range(10, 110), step(30)", left - 44, 28, 14, muted());
                            components::slider(ui, "workspace.step")
                                .size(left - 44, 34)
                                .theme(theme())
                                .range(10, 110)
                                .step(30)
                                .value(level)
                                .onChange([this](float value) {
                                    level = value;
                                })
                                .build();
                            ui.row("workspace.pickers")
                                .size(left - 44, 40)
                                .gap(10)
                                .content([&] {
                                    const float cell = (left - 64) / 3;
                                    button(ui, "workspace.date", "日期", cell, [this] {
                                        dateOpen = true;
                                    }, false, 0xf073);
                                    button(ui, "workspace.time", "时间", cell, [this] {
                                        timeOpen = true;
                                    }, false, 0xf017);
                                    button(ui, "workspace.color", "颜色", cell, [this] {
                                        colorOpen = true;
                                    }, false, 0xf53f);
                                })
                                .build();
                            code(ui, "workspace.code", "range(10, 110).step(30)\n// 110 → 100 → 70 → 40 → 10", left - 44, 78);
                        });

                        panel(ui, "workspace.preview", right, height - 56, [&] {
                            badge(ui, "workspace.preview.badge", "LIVE WORKSPACE", 158, projectColor);
                            text(ui, "workspace.preview.name", savedName, right - 44, 66, 29, theme().text);
                            metric(ui, "workspace.preview.rate", savedRate == 0 ? "100" : savedRate == 1 ? "1,000" : "10,000",
                                   "已保存采样率 / Hz", right - 44);
                            section(ui, "workspace.preview.status", savedStreaming ? "实时预览已启用" : "实时预览已关闭",
                                    "表单和弹层的层级、焦点及布局由框架管理。", right - 44);
                            button(ui, "workspace.modal", "打开模态对话框", right - 44, [this] {
                                modal = true;
                            }, false, 0xf2d0);
                            button(ui, "workspace.window", "独立预览窗口", right - 44, [this] {
                                openPreview();
                            }, false, 0xf24d);
                            text(ui, "workspace.count", std::to_string(year) + "/" + std::to_string(month) + "/" + std::to_string(day) +
                                 "   " + std::to_string(hour) + ":" + std::to_string(minute), right - 44, 28, 14, muted());
                            std::vector<float> signal;
                            for (int i = 0; i < 120; ++i) {
                                signal.push_back(std::sin(i * .12f) * .6f + .2f * std::cos(i * .31f));
                            }
                            components::lineChart(ui, "workspace.preview.chart")
                                .size(right - 44, std::max(110.f, height - 557))
                                .theme(theme())
                                .title("Signal preview / local sample")
                                .values(std::move(signal))
                                .range(-1, 1)
                                .build();
                        });
                    })
                    .build();
            })
            .build();
    }

    void overlay(eui::Ui& ui, const eui::Screen& screen) {
        if (dateOpen) {
            components::datePicker(ui, "workspace.date.picker")
                .size(360, 360)
                .screen(screen.width, screen.height)
                .theme(theme())
                .date(year, month, day)
                .open(dateOpen)
                .onChange([this](int y, int m, int d) {
                    year = y;
                    month = m;
                    day = d;
                })
                .onOpenChange([this](bool value) {
                    dateOpen = value;
                })
                .build();
        }
        if (timeOpen) {
            components::timePicker(ui, "workspace.time.picker")
                .size(320, 360)
                .screen(screen.width, screen.height)
                .theme(theme())
                .time(hour, minute)
                .open(timeOpen)
                .onChange([this](int h, int m) {
                    hour = h;
                    minute = m;
                })
                .onOpenChange([this](bool value) {
                    timeOpen = value;
                })
                .build();
        }
        if (colorOpen) {
            components::colorPicker(ui, "workspace.color.picker")
                .size(360, 340)
                .screen(screen.width, screen.height)
                .theme(theme())
                .value(projectColor)
                .open(colorOpen)
                .onChange([this](eui::Color value) {
                    projectColor = value;
                })
                .onOpenChange([this](bool value) {
                    colorOpen = value;
                })
                .build();
        }
        if (!modal) {
            return;
        }
        components::dialog(ui, "workspace.dialog")
            .screen(screen.width, screen.height)
            .size(580, 330)
            .theme(theme())
            .title("一个真正可操作的桌面工作流")
            .message("Tab 在模态范围内移动焦点，Escape 关闭。高层级弹窗不会被下拉菜单或滑块抢走交互。")
            .open(modal)
            .primaryText("应用并关闭")
            .secondaryText("取消")
            .onPrimary([this] {
                apply();
                modal = false;
            })
            .onSecondary([this] {
                modal = false;
            })
            .onOpenChange([this](bool value) {
                modal = value;
            })
            .build();
    }

    void openPreview() {
        const auto name = savedName;
        const auto config = app::DslWindowConfig{}
            .title("EUI-NEO / Independent preview")
            .pageId("evolution.preview")
            .logicalWindowSize(700, 450)
            .clearColor(theme().background);

        app::openWindow(config, [name](eui::Ui& ui, const eui::Screen& screen) {
            ui.rect("preview.background")
                .size(screen.width, screen.height)
                .color(theme().background)
                .build();
            ui.column("preview")
                .size(screen.width, screen.height)
                .padding(36)
                .gap(20)
                .content([&] {
                    badge(ui, "preview.badge", "INDEPENDENT WINDOW", 210);
                    text(ui, "preview.title", name, screen.width - 72, 80, 36);
                    paragraph(ui, "preview.description", "这是独立的原生子窗口。它有自己的 Ui、状态和 DPI 换算，可单独移动、缩放与关闭。",
                              screen.width - 72, 100, 19);
                    code(ui, "preview.code", "logicalWindowSize(700, 450)\napp::openWindow(config, compose);", screen.width - 72, 100);
                })
                .build();
        });
    }
};

} // namespace evolution
