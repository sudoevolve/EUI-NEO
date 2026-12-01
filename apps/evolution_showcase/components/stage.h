#pragma once

#include "pages/page_context.h"

namespace evolution {

inline void text(eui::Ui& ui, const std::string& id, const std::string& value,
                 float width, float height = 28, float size = 17,
                 eui::Color color = theme().text) {
    ui.text(id)
        .size(width, height)
        .text(value)
        .fontSize(size)
        .lineHeight(size * 1.45f)
        .color(color)
        .verticalAlign(eui::VerticalAlign::Center)
        .maxLines(1)
        .overflow(eui::overflow::Ellipsis)
        .build();
}

inline void paragraph(eui::Ui& ui, const std::string& id, const std::string& value,
                      float width, float height = 60, float size = 17,
                      eui::Color color = muted()) {
    ui.text(id)
        .size(width, height)
        .text(value)
        .fontSize(size)
        .lineHeight(size * 1.55f)
        .color(color)
        .wrap()
        .overflow(eui::overflow::Ellipsis)
        .build();
}

inline void button(eui::Ui& ui, const std::string& id, const std::string& label,
                   float width, std::function<void()> click, bool primary = false,
                   unsigned int icon = 0, float height = 40) {
    auto control = components::button(ui, id)
        .size(width, height)
        .theme(theme(), primary)
        .text(label)
        .fontSize(15)
        .iconSize(15)
        .transition(motion())
        .onClick(std::move(click));
    if (icon != 0) {
        control.icon(icon);
    }
    control.build();
}

template <typename Content>
void panel(eui::Ui& ui, const std::string& id, float width, float height, Content content,
           eui::Color accent = theme().border) {
    ui.stack(id)
        .size(width, height)
        .content([&] {
            ui.rect(id + ".surface")
                .fill()
                .radius(18)
                .color(theme().surface)
                .border(1, accent)
                .build();

            ui.column(id + ".body")
                .fill()
                .padding(22)
                .gap(12)
                .content(content)
                .build();
        })
        .build();
}

inline void badge(eui::Ui& ui, const std::string& id, const std::string& label,
                  float width, eui::Color color = theme().primary) {
    ui.stack(id)
        .size(width, 28)
        .content([&] {
            ui.rect(id + ".bg")
                .fill()
                .radius(7)
                .color(components::theme::withAlpha(color, 0.1f))
                .border(1, components::theme::withAlpha(color, 0.2f))
                .build();

            ui.text(id + ".label")
                .fill()
                .text(label)
                .fontSize(12)
                .color(color)
                .horizontalAlign(eui::HorizontalAlign::Center)
                .verticalAlign(eui::VerticalAlign::Center)
                .build();
        })
        .build();
}

inline void code(eui::Ui& ui, const std::string& id, const std::string& value,
                 float width, float height = 120) {
    ui.stack(id)
        .size(width, height)
        .content([&] {
            ui.rect(id + ".bg")
                .fill()
                .color(presenter().light ? "#E7ECF8" : "#0B1220")
                .radius(10)
                .build();

            ui.text(id + ".source")
                .position(16, 12)
                .size(std::max(1.f, width - 32), height - 24)
                .text(value)
                .fontFamily("Consolas")
                .fontSize(14)
                .lineHeight(22)
                .color(cyan())
                .wrap()
                .overflow(eui::overflow::Ellipsis)
                .build();
        })
        .build();
}

inline void metric(eui::Ui& ui, const std::string& id, const std::string& value,
                   const std::string& label, float width, eui::Color color = theme().primary) {
    if (presenter().light) {
        color = theme().primary;
    }
    ui.column(id)
        .size(width, 86)
        .gap(3)
        .content([&] {
            text(ui, id + ".value", value, width, 52, 38, color);
            text(ui, id + ".label", label, width, 24, 13, muted());
        })
        .build();
}

inline void section(eui::Ui& ui, const std::string& id, const std::string& title,
                    const std::string& detail, float width) {
    text(ui, id + ".title", title, width, 30, 20, theme().text);
    if (!detail.empty()) {
        paragraph(ui, id + ".detail", detail, width, 48, 15, muted());
    }
}

} // namespace evolution
