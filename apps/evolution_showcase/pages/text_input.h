#pragma once

#include "components/stage.h"
#if defined(SHOWCASE_HAS_KEYBOARD)
#include "modules/keyboard/keyboard.h"
#endif

namespace evolution {

struct TextPage {
    float sampleWidth = 250;
    std::string summary = "从一行标题到多行摘要，文本现在能适应真正的桌面布局。中文、组合音标 é 与 emoji 👩‍💻 一起参与排版。";
    std::string password = "EUI-video-demo";
    std::string editor = "在这里输入中文、粘贴长文，试试 Ctrl+Z / Ctrl+Y。\n\n这是有滚动条和撤销历史预算的原生输入框。\n组合输入、选择和光标跟随仍正常工作。";
    int history = 1;
    bool keyboardRequested = false;
#if defined(SHOWCASE_HAS_KEYBOARD)
    modules::keyboard::KeyboardPanelController keyboard;
#endif

    void compose(eui::Ui& ui, float width, float height) {
#if defined(SHOWCASE_HAS_KEYBOARD)
        keyboard.setAppearance(presenter().light ? modules::keyboard::KeyboardTheme::Light :
                                                 modules::keyboard::KeyboardTheme::Night, theme().primary);
        if (keyboardRequested) {
            keyboard.bindInput("evolution.showcase.stage.chapter.3.text.editor", editor, true);
            ui.requestFocus("text.editor.hit");
            keyboardRequested = false;
        }
#endif
        const float left = (width - 20) * .55f;
        const float right = width - left - 20;
        const float inner = left - 44;
        const float limit = std::max(180.f, inner - 20);
        const float shownWidth = std::clamp(sampleWidth, 150.f, limit);

        ui.row("text.columns")
            .size(width, height)
            .gap(20)
            .content([&] {
                panel(ui, "text.typesetting", left, height, [&] {
                    section(ui, "text.heading", "同一段原文，三种显示方式", "有色背景标出设置的文本宽度。拖动滑块，直接观察区别。", inner);
                    ui.row("text.width.row")
                        .size(inner, 34)
                        .gap(12)
                        .content([&] {
                            components::slider(ui, "text.width")
                                .size(inner - 100, 34)
                                .theme(theme())
                                .range(150, limit)
                                .value(shownWidth)
                                .onChange([this](float value) {
                                    sampleWidth = value;
                                })
                                .build();
                            text(ui, "text.width.value", number(shownWidth, 0) + " px", 88, 34, 15, cyan());
                        })
                        .build();

                    const eui::overflow modes[]{
                        eui::overflow::Visible,
                        eui::overflow::Clip,
                        eui::overflow::Ellipsis
                    };
                    const char* labels[]{"Visible / 默认", "Clip / 硬裁剪", "Ellipsis / 省略"};
                    for (int i = 0; i < 3; ++i) {
                        const auto id = "text.sample." + std::to_string(i);
                        text(ui, id + ".name", labels[i], inner, 22, 13, muted());
                        ui.stack(id)
                            .size(inner, 42)
                            .clip()
                            .content([&] {
                                ui.rect(id + ".width")
                                    .size(shownWidth, 42)
                                    .radius(4)
                                    .color(presenter().light ? "#DEE5F6" : "#233149")
                                    .border(1, "#6574AA")
                                    .build();
                                ui.text(id + ".value")
                                    .size(shownWidth, 42)
                                    .text(summary)
                                    .fontSize(20)
                                    .color(theme().text)
                                    .verticalAlign(eui::VerticalAlign::Center)
                                    .maxLines(1)
                                    .overflow(modes[i])
                                    .build();
                            })
                            .build();
                    }

                    text(ui, "text.multiline.label", "wrap + maxLines(2)", inner, 22, 13, muted());
                    ui.text("text.multiline")
                        .size(shownWidth, 68)
                        .text(summary)
                        .fontSize(20)
                        .lineHeight(30)
                        .color(cyan())
                        .wrap()
                        .maxLines(2)
                        .overflow(eui::overflow::Ellipsis)
                        .build();
                    code(ui, "text.source", ".width(available)\n.wrap().maxLines(2)\n.overflow(eui::overflow::Ellipsis)", inner, 100);
                });

                panel(ui, "text.editing", right, height, [&] {
                    section(ui, "text.edit.heading", "输入，应该自然。", "业务值保持原文；显示与编辑各司其职。", right - 44);
                    components::input(ui, "text.summary.edit")
                        .size(right - 44, 44)
                        .theme(theme())
                        .value(summary)
                        .accessibleName("修改左侧演示文本")
                        .onChange([this](const std::string& value) {
                            summary = value;
                        })
                        .build();
                    components::input(ui, "text.secret")
                        .size(right - 44, 48)
                        .theme(theme())
                        .password()
                        .value(password)
                        .accessibleName("密码演示")
                        .onChange([this](const std::string& value) {
                            password = value;
                        })
                        .build();
                    components::segmented(ui, "text.history")
                        .size(right - 44, 36)
                        .theme(theme())
                        .items({"关闭撤销", "2 MiB 历史"})
                        .selected(history)
                        .onChange([this](int value) {
                            history = value;
                        })
                        .build();
                    components::input(ui, "text.editor")
                        .size(right - 44, std::max(180.f, height - 365))
                        .theme(theme())
                        .multiline()
                        .scrollbar()
                        .undoByteBudget(history ? 2 * 1024 * 1024 : 0)
                        .value(editor)
                        .accessibleName("中文与多行编辑器")
                        .onChange([this](const std::string& value) {
                            editor = value;
                        })
                        .build();
#if defined(SHOWCASE_HAS_KEYBOARD)
                    button(ui, "text.keyboard", "屏幕键盘", right - 44, [this] {
                        keyboardRequested = true;
                    }, false, 0xf11c);
#endif
                });
            })
            .build();
    }

    void overlay(eui::Ui& ui, const eui::Screen& screen) {
#if defined(SHOWCASE_HAS_KEYBOARD)
        keyboard.compose(ui, "text.keyboard.panel", screen.width, screen.height);
#endif
    }
};

} // namespace evolution
