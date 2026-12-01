#pragma once

#include "components/stage.h"

namespace evolution {

struct InteractionPage {
    float x = 0;
    float y = 0;
    float scale = 1;
    float angle = 0;
    unsigned int touches = 0;
    int gestures = 0;
    int clicks = 0;
    std::string source = "等待拖动、滚动或真实手势";

    void compose(eui::Ui& ui, float width, float height) {
        const float side = std::min(306.f, width * .29f);
        const float canvas = width - side - 20;

        ui.row("interaction.columns")
            .size(width, height)
            .gap(20)
            .content([&] {
                ui.stack("interaction.canvas")
                    .size(canvas, height)
                    .clip()
                    .content([&] {
                        ui.rect("interaction.hit")
                            .fill()
                            .color(theme().surface)
                            .opacity(presenter().transparentCanvas ? .08f : 1.f)
                            .radius(18)
                            .border(1, theme().border)
                            .onDrag([this, canvas, height](const core::dsl::DragEvent& event) {
                                x = std::clamp(x + static_cast<float>(event.deltaX), -canvas * .3f, canvas * .3f);
                                y = std::clamp(y + static_cast<float>(event.deltaY), -height * .3f, height * .3f);
                                source = "拖动事件 / 捕获期间持续更新";
                            })
                            .onScroll([this](const core::ScrollEvent& event) {
                                const double amount = event.pixelY != 0 ? event.pixelY / 100 : event.y;
                                scale = std::clamp(scale * static_cast<float>(std::exp(amount * .09)), .4f, 1.9f);
                                source = "滚动事件 / 像素与步进输入";
                            })
                            .onGesture([this](const core::GestureEvent& event) {
                                touches = event.touchCount;
                                ++gestures;
                                x = std::clamp(x + static_cast<float>(event.deltaX), -200.f, 200.f);
                                y = std::clamp(y + static_cast<float>(event.deltaY), -150.f, 150.f);
                                scale = std::clamp(scale * static_cast<float>(event.scale), .4f, 1.9f);
                                angle += static_cast<float>(event.rotation);
                                source = "原生 GestureEvent / " + std::to_string(touches) + " 触点";
                            })
                            .build();

                        for (int i = 1; i < 12; ++i) {
                            ui.rect("interaction.grid.x." + std::to_string(i))
                                .position(canvas * i / 12, 1)
                                .size(1, height - 2)
                                .color(theme().border)
                                .opacity(.32f)
                                .build();
                        }
                        for (int i = 1; i < 9; ++i) {
                            ui.rect("interaction.grid.y." + std::to_string(i))
                                .position(1, height * i / 9)
                                .size(canvas - 2, 1)
                                .color(theme().border)
                                .opacity(.32f)
                                .build();
                        }

                        ui.stack("interaction.card")
                            .position(canvas * .5f - 122, height * .5f - 140)
                            .size(244, 280)
                            .translate(x, y)
                            .rotate(angle * 3.14159265f / 180)
                            .scale(scale)
                            .content([&] {
                                ui.rect("interaction.card.bg")
                                    .fill()
                                    .radius(24)
                                    .gradient(theme().primary, "#158BA7", eui::GradientDirection::Vertical)
                                    .shadow(40, 0, 16, {0, 0, 0, .35f})
                                    .build();
                                ui.text("interaction.card.icon")
                                    .position(34, 30)
                                    .size(176, 100)
                                    .icon(0xf256)
                                    .fontSize(72)
                                    .color("#FFFFFF")
                                    .horizontalAlign(eui::HorizontalAlign::Center)
                                    .build();
                                ui.text("interaction.card.name")
                                    .position(25, 158)
                                    .size(194, 40)
                                    .text("DIRECT INPUT")
                                    .fontSize(23)
                                    .color("#FFFFFF")
                                    .horizontalAlign(eui::HorizontalAlign::Center)
                                    .build();
                                ui.text("interaction.card.detail")
                                    .position(20, 218)
                                    .size(204, 30)
                                    .text("拖动 · 缩放 · 旋转")
                                    .fontSize(17)
                                    .color("#D1FAFF")
                                    .horizontalAlign(eui::HorizontalAlign::Center)
                                    .build();
                            })
                            .build();
                    })
                    .build();

                panel(ui, "interaction.inspector", side, height, [&] {
                    section(ui, "interaction.heading", "每个动作都有反馈", "鼠标可完成画布操作；真实多指数据取决于设备、驱动和平台。", side - 44);
                    text(ui, "interaction.rotation.label", "旋转 / " + number(angle, 0) + "°", side - 44, 28, 15, theme().text);
                    components::slider(ui, "interaction.angle")
                        .size(side - 44, 34)
                        .theme(theme())
                        .range(-180, 180)
                        .value(angle)
                        .onChange([this](float value) {
                            angle = value;
                            source = "旋转滑块 / 非原生手势";
                        })
                        .build();
                    text(ui, "interaction.scale.label", "缩放 / " + number(scale, 2) + "×", side - 44, 28, 15, theme().text);
                    components::slider(ui, "interaction.scale")
                        .size(side - 44, 34)
                        .theme(theme())
                        .range(.4f, 1.9f)
                        .value(scale)
                        .onChange([this](float value) {
                            scale = value;
                        })
                        .build();
                    button(ui, "interaction.reset", "复位画布", side - 44, [this] {
                        x = y = angle = 0;
                        scale = 1;
                    }, true);
                    button(ui, "interaction.focus", "点击后，再按 Tab", side - 44, [this] {
                        ++clicks;
                    });
                    button(ui, "interaction.transparent", presenter().transparentCanvas ? "恢复不透明画布" : "透明画布实验", side - 44, [] {
                        if (!transparentRequested()) {
                            presenter().notice = "透明窗口需启动前设置 EUI_EVOLUTION_TRANSPARENT=1，再进入本章。默认录制窗口保持不透明。";
                            return;
                        }
                        presenter().transparentCanvas = !presenter().transparentCanvas;
                        presenter().notice = "透明 framebuffer 已在启动时请求；实际透出桌面需要 GLFW 和窗口合成器支持，SDL2 不支持。";
                    });
                    text(ui, "interaction.clicks", "按钮激活 " + std::to_string(clicks) + " 次", side - 44, 28, 15, theme().text);
                    paragraph(ui, "interaction.source", source, side - 44, 70, 15, cyan());
                    text(ui, "interaction.gestures", "真实手势事件 " + std::to_string(gestures), side - 44, 28, 14, muted());
                    text(ui, "interaction.semantics", "语义节点 " + std::to_string(presenter().semanticCount), side - 44, 24, 13, muted());
                    text(ui, "interaction.focused", "焦点 / " + presenter().focusedName, side - 44, 24, 13, theme().text);
                    paragraph(ui, "interaction.note", "鼠标/触摸操作不显示通用键盘焦点框；Tab 导航显示焦点。手势不会在没有设备数据时伪造。", side - 44, 90, 13, muted());
                });
            })
            .build();
    }
};

} // namespace evolution
