#pragma once

namespace core::dsl {

inline bool Runtime::pickLayout(const Element& node, const PointerEvent& event, float scale,
                                const RenderTransform& parent, bool disabled) {
    auto& debug = ui_.inspector_;
    if (node.id == debug.overlayId || node.opacity <= 0 || node.accessibleHidden) return false;
    const auto transform = instances_.renderTransform(node, scale, parent);
    if (transform.opacity <= 0) return false;
    const Rect frame = toPixelRect(node.frame, scale);
    const auto matrix = hitMatrixForElement(node, scale, frame, transform);
    TransformMatrix inverse;
    if (!inverseMatrix(matrix, inverse)) return false;
    const auto local = transformPoint(inverse, float(event.x), float(event.y));
    const bool inside = frame.width > 0 && frame.height > 0 && frame.contains(local.x, local.y);
    if (node.clip && !inside) return false;

    debug.path.push_back({node.id, toLogicalRect(applyTransformMatrix(frame, matrix), scale),
                          node.margin, node.padding, node.kind, disabled || node.disabled});
    for (auto it = node.orderedChildren.rbegin(); it != node.orderedChildren.rend(); ++it)
        if (pickLayout(**it, event, scale, transform, disabled || node.disabled)) return true;
    if (inside && node.id != ui_.generatedFocusRingOwner_ + ".focusRing") return true;
    debug.path.pop_back();
    return false;
}

inline void Runtime::inspectPointer(const PointerEvent& event, float scale, core::window::Handle window) {
    auto& debug = ui_.inspector_;
    const bool press = event.isPress(PointerButton::Left);
    if (scale <= 0 || (!press && event.action != PointerAction::Move)) return;
    // Follow layout and scroll changes while pinned. Keep the original target,
    // even if the pointer has since moved onto a different control.
    if (!press && debug.locked) {
        RenderTransform transform;
        bool disabled = false;
        const auto changed = [](EdgeInsets a, EdgeInsets b) {
            return a.left != b.left || a.top != b.top || a.right != b.right || a.bottom != b.bottom;
        };
        for (auto& entry : debug.path) {
            const auto* node = ui_.find(entry.id);
            if (!node || node->opacity <= 0 || node->accessibleHidden) {
                debug.locked = false;
                debug.path.clear();
                debug.feedback.clear();
                composeRequested_ = true;
                requestFullPaint();
                return;
            }
            transform = instances_.renderTransform(*node, scale, transform);
            const auto frame = toPixelRect(node->frame, scale);
            const auto matrix = hitMatrixForElement(*node, scale, frame, transform);
            const auto next = toLogicalRect(applyTransformMatrix(frame, matrix), scale);
            disabled = disabled || node->disabled;
            if (next.x != entry.bounds.x || next.y != entry.bounds.y ||
                next.width != entry.bounds.width || next.height != entry.bounds.height ||
                disabled != entry.disabled || changed(entry.margin, node->margin) ||
                changed(entry.padding, node->padding)) {
                composeRequested_ = true;
                requestFullPaint();
            }
            entry.bounds = next;
            entry.disabled = disabled;
            entry.margin = node->margin;
            entry.padding = node->padding;
        }
        return;
    }
    const auto over = [&](const char* suffix) {
        auto* node = ui_.find(debug.overlayId + suffix);
        return node && toPixelRect(node->frame, scale).contains(event.x, event.y);
    };
    const auto refresh = [&] {
        debug.feedback.clear();
        const auto* selected = debug.selected();
        debug.snippet = selected && debug.locked && debug.source ? debug.source(selected->id) : std::string{};
        debug.starter = !debug.snippet.empty() && debug.starterForSource
            ? debug.starterForSource(debug.snippet) : std::string{};
        composeRequested_ = true;
        requestFullPaint();
    };
    if (!debug.overlayId.empty() && over(".panel")) {
        if (!press) return;
        const auto* selected = debug.selected();
        if (over(".close")) {
            debug.active = debug.locked = false;
            debug.path.clear();
        } else if (selected && (over(".copy") || over(".starter") || over(".id"))) {
            const bool code = over(".copy");
            const bool starter = over(".starter");
            const auto& text = code ? debug.snippet : starter ? debug.starter : selected->id;
            if (!text.empty()) {
                core::window::setClipboardText(text);
                debug.feedback = core::window::clipboardText(window) == text
                    ? (code ? "Gallery source copied" : starter ? "Starter copied · Paste inside compose()" : "ID copied")
                    : "Copy failed";
                composeRequested_ = true;
                requestFullPaint();
            }
            return;
        } else if (over(".parent") && debug.level > 0) {
            --debug.level;
            debug.locked = true;
        } else if (over(".child") && debug.level + 1 < debug.path.size()) {
            ++debug.level;
            debug.locked = true;
        } else if (over(".pick")) {
            debug.locked = false;
            debug.path.clear();
        } else return;
        refresh();
        return;
    }

    const auto* last = debug.selected();
    const std::string previous = last ? last->id : "";
    const Rect bounds = last ? last->bounds : Rect{};
    debug.path.clear();
    const auto& roots = ui_.orderedRoots();
    for (auto it = roots.rbegin(); it != roots.rend(); ++it)
        if (pickLayout(**it, event, scale, {}, false)) break;
    debug.level = debug.path.empty() ? 0 : debug.path.size() - 1;
    // Group internal labels and hit areas with their component, but never climb
    // from user-provided content into the enclosing viewport, card or list.
    for (std::size_t i = debug.path.size(); i > 0; --i) {
        const auto boundary = debug.boundaries.find(debug.path[i - 1].id);
        if (boundary == debug.boundaries.end()) continue;
        if (boundary->second == Ui::Inspector::Boundary::Component) debug.level = i - 1;
        break;
    }
    const auto* next = debug.selected();
    debug.locked = press && next;
    if (press || (!next && !previous.empty()) || (next && (next->id != previous ||
        next->bounds.x != bounds.x || next->bounds.y != bounds.y ||
        next->bounds.width != bounds.width || next->bounds.height != bounds.height))) refresh();
}

inline void Runtime::composeInspector(const Screen& screen) {
    auto& debug = ui_.inspector_;
    if (debug.selected() && !ui_.find(debug.selected()->id)) {
        debug.path.clear();
        debug.locked = false;
        debug.feedback.clear();
    }
    debug.overlayId = ui_.resolveId("__euiInspector");
    while (ui_.find(debug.overlayId)) debug.overlayId += "_";
    const auto& id = debug.overlayId;
    const auto* item = debug.selected();
    const float width = std::min(debug.starterForSource ? 502.f : 420.f, std::max(1.f, screen.width - 16));
    const int actions = debug.starterForSource ? 6 : debug.source ? 5 : 4;
    const bool twoRows = width < actions * 73.f;
    const float height = item ? (twoRows ? 230.f : 194.f) : 68.f;
    const float left = item && item->bounds.x + item->bounds.width / 2 > screen.width / 2 ? 8 : screen.width - width - 8;
    const float top = item && item->bounds.y < height + 16 ? std::max(8.f, screen.height - height - 8) : 8;
    const auto number = [](float v) {
        char text[32];
        std::snprintf(text, sizeof(text), "%.1f", double(v));
        return std::string(text);
    };
    const auto edges = [&](EdgeInsets e) {
        return number(e.left) + "   " + number(e.top) + "   " + number(e.right) + "   " + number(e.bottom);
    };
    const Color accent{0.27f, 0.91f, 0.80f, 1};
    ui_.stack(id).size(screen.width, screen.height).zIndex(2147483647).accessibleHidden().content([&] {
        if (item) {
            const Rect b = item->bounds;
            const auto m = item->margin, p = item->padding;
            auto outline = [&](const char* suffix, Rect r, Color color) {
                if (r.width > 0 && r.height > 0)
                    ui_.rect(id + suffix).position(r.x, r.y).size(r.width, r.height)
                        .color({color.r, color.g, color.b, .07f}).border(1.5f, color);
            };
            if (m.left + m.right + m.top + m.bottom > 0)
                outline(".margin", {b.x-m.left, b.y-m.top, b.width+m.left+m.right, b.height+m.top+m.bottom}, {1,.67f,.24f,1});
            outline(".bounds", b, accent);
            if (p.left + p.right + p.top + p.bottom > 0)
                outline(".padding", {b.x+p.left, b.y+p.top, b.width-p.left-p.right, b.height-p.top-p.bottom}, {.57f,.65f,1,1});
        }
        ui_.rect(id + ".panel").position(left,top).size(width,height).radius(10)
            .color({.055f,.075f,.12f,.98f}).border(1,{.25f,.32f,.42f,1});
        const auto label = [&](std::string suffix, std::string text, float x, float y, float w, Color color) {
            ui_.text(id + suffix).position(left+x,top+y).size(std::max(1.f,w),22)
                .text(std::move(text)).fontSize(14).lineHeight(18).color(color)
                .verticalAlign(VerticalAlign::Center).overflow(overflow::Ellipsis);
        };
        const Color white{.95f,.97f,1,1};
        label(".title", debug.locked ? "LAYOUT   /   Selected" : "LAYOUT   /   Click to select", 12,8,width-96,accent);
        label(".close","Esc  Close",width-78,8,72,white);
        if (!item) {
            label(".help","Pick a control to inspect its size and spacing",12,34,width-24,white);
            return;
        }
        const auto& b = item->bounds;
        label(".name",item->id,12,33,width-24,white);
        label(".size",number(b.width)+" x "+number(b.height)+"     X "+number(b.x)+"    Y "+number(b.y)
              +(item->disabled ? "    disabled" : ""),12,56,width-24,accent);
        label(".outer","Margin    "+edges(item->margin),12,79,width-24,{1,.72f,.36f,1});
        label(".inner","Padding  "+edges(item->padding),12,102,width-24,{.68f,.75f,1,1});
        label(".info",debug.feedback.empty() ? "Left / Top / Right / Bottom    ·    logical units" : debug.feedback,
              12,125,width-24,white);
        const int columns = twoRows ? (actions + 1) / 2 : actions;
        const float step = (width - 16) / columns;
        const auto action = [&](int slot, const char* suffix, const char* caption, bool enabled) {
            const float x = 8 + (slot % columns)*step;
            const float y = 153.f + (slot / columns) * 36.f;
            ui_.rect(id + suffix).position(left+x,top+y).size(step-3,32).radius(5)
                .color(enabled ? Color{.13f,.24f,.30f,1} : Color{.10f,.13f,.18f,1});
            label(std::string(suffix)+".text",caption,x+5,y+5,step-9,enabled ? accent : Color{.48f,.53f,.61f,1});
        };
        action(0,".pick","Pick",true);
        action(1,".parent","Parent",debug.level > 0);
        action(2,".child","Child",debug.level + 1 < debug.path.size());
        action(3,".id","Copy ID",true);
        if (debug.source) action(4,".copy","Copy C++",!debug.snippet.empty() && debug.locked);
        if (debug.starterForSource) action(5,".starter","Starter",!debug.starter.empty() && debug.locked);
    });
}

} // namespace core::dsl
