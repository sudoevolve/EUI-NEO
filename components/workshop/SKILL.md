# Workshop Component Porting Skill

Use this guide to port a web or CSS control to EUI-NEO and to maintain the builders in `components/workshop/`.

## Goal

Build a reusable control from EUI layout, drawing and input primitives. Pick a reference implementation based on the interaction you need.

| Header | Public factory | Implementation to reuse |
| --- | --- | --- |
| [heart_switch.h](heart_switch.h) | `heartSwitch` | Two-way boolean binding, tinted SVG layers and a short animation on activation |
| [neumorphic_button.h](neumorphic_button.h) | `neumorphicButton` | Pressed state, paired outer shadows and inset shadows |
| [tilt_card.h](tilt_card.h) | `tiltCard` | Fixed hit area and pointer-driven perspective. `.maxTilt()` takes radians. |
| [card_slider.h](card_slider.h) | `cardSlider` | Card transitions, scrolling and autoplay. Use `.items()`, `.currentIndex()` and `.onChange()`. Timing uses `.duration()` and `.interval()` in seconds. |

Application code includes `eui_neo.h` and uses factories in `components::workshop`. Check the target header before using a modifier. For example, `cardSlider` has no `.bind()` or `.transition()` method.

## Placement

- Put workshop components in `components/workshop/`.
- Use namespace `components::workshop`.
- Export public workshop headers from `components/components.h`.
- Keep foundational containers and general-purpose controls in `components/`.

## Porting Workflow

1. Identify the web component states.
   - normal
   - hover
   - pressed / active
   - disabled, if present
   - focus, only when keyboard input matters

2. Translate CSS layers into DSL layers.
   - `background`, `border-radius`, `box-shadow` -> `ui.rect(...)`
   - text content -> `ui.text(...)`
   - icons -> `ui.text(...).icon(...)` or existing icon helpers
   - SVG icons -> use `ui.svg(...)` with inline SVG markup when exact path fidelity matters
   - pseudo-elements such as `::before` / `::after` -> extra rect/text layers with stable IDs
   - CSS transforms -> `.translate(...)`, `.scale(...)`, `.rotate(...)`, `.rotateX(...)`, `.rotateY(...)`, `.perspective(...)`, `visualStateFrom(...)`

3. Translate CSS shadows carefully.
   - one outer `box-shadow` -> `.shadow(...)`
   - one inset `box-shadow` -> `.insetShadow(...)`
   - multiple shadows -> multiple transparent rect layers
   - when hiding an animated shadow, keep the RGB and set alpha to `0.0f` to avoid a color shift

4. Keep IDs stable within the current page and loader scope.
   - use the caller’s ID for the root and derive child IDs such as `id_ + ".hit"` and `id_ + ".surface"`
   - give repeated controls a stable item key so a reorder preserves state on the right item
   - keep animated layers present and vary their opacity across pressed and hover states

5. Theme the component.
   - apply `.theme(tokens)` first, then `.style(...)` to override the derived style
   - use the caller’s tokens for light and dark defaults. Changing `tokens.primary` in Gallery affects only that app
   - derive colors from the surface the component is meant to sit on
   - avoid drawing an extra background panel unless the source design explicitly has one

6. Keep the call site short. This declaration inside `compose` builds at the end of the statement.

   ```cpp
   components::workshop::tiltCard(ui, "demo.preview")
       .theme(components::theme::light())
       .size(320.0f, 180.0f)
       .maxTilt(0.14f)
       .transition(0.18f);
   ```

7. Preserve exact SVG shapes when needed.
   - If the source component is fundamentally an SVG path, do not approximate it with rect/polygon unless the user explicitly wants a DSL-only drawing.
   - Inline the SVG string in the component header when portability matters.
   - Render inline SVG through `ui.svg(...).source(svg).tint(color).contain()`.
   - Keep the SVG fill white and use image tint for theme colors.
   - Avoid adding repo asset files for one-off workshop components unless the user asks for external assets.

## Builder lifecycle

The four Workshop builders use the same completion guard as the other built-in components. A temporary builds at the end of its full expression. A named builder normally builds at scope exit. Locals are destroyed in reverse declaration order. Call `.build()` inside the intended parent when child order, a pending query or a short-lived capture matters. Call `.cancel()` to skip the declaration. Direct DSL factories such as `ui.rect()` create nodes immediately.

Use this pattern in a new component header. The guard belongs after the UI reference in the member list.

```cpp
#pragma once

#include "core/dsl.h"
#include <string>
#include <utility>

namespace components::workshop {

class AccentBarBuilder {
public:
    AccentBarBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}

    ~AccentBarBuilder() noexcept(false) {
        if (buildCheck_.automatic()) build();
    }

    AccentBarBuilder& color(core::Color value) {
        color_ = value;
        return *this;
    }

    void cancel() { buildCheck_.start(); }

    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        ui_.rect(id_).size(48.0f, 4.0f).radius(2.0f).color(color_);
    }

private:
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    core::Color color_ = core::Color::fromHex(0x4867DA);
};

inline AccentBarBuilder accentBar(core::dsl::Ui& ui, const std::string& id) {
    return AccentBarBuilder(ui, id);
}

} // namespace components::workshop
```

- Acquire one guard with `ui_.componentBuild()`. Copies share completion status. The first `build()` or `cancel()` wins, and only the last surviving copy can auto-build. Keep builders inside their composition.
- The destructor checks `automatic()` to skip construction during exception unwinding or after the frame ends. Gate every side effect in `build()` behind `start()`, including state changes and inspector markers.
- Call `ui_.markComponent(id_)` for the component root. For caller-supplied child declarations, invoke `ui_.componentContent(callback, ...)` inside the appropriate parent. This lets the inspector select those children separately. See [sidebar.h](../sidebar.h).

## Observable state and local updates

Use `ui.state<T>(id)` for animation timers and other per-instance visual state. The page or application owns business values and must keep bound signals alive while callbacks can run.

The following code belongs directly in `compose`. The heart and label subscribe inside one independent top-level layout.

```cpp
auto* liked = &ui.state<eui::Signal<bool>>("favorites.liked");
ui.row("favorites").size(240.0f, 56.0f).gap(12.0f)
    .reactiveContent([liked](eui::Ui& body) {
        components::workshop::heartSwitch(body, "favorites.switch")
            .size(48.0f, 48.0f)
            .bind(*liked);
        body.text("favorites.label").text(liked->get() ? "Saved" : "Save");
    });
```

- `heartSwitch(ui, id).bind(signal)` reads the current value and writes the next value before invoking an optional `.onChange()` observer. Registration order does not change that sequence. Use `.checked(value).onChange(...)` if the owner must validate the change before accepting it.
- During composition, `get()` and `value()` subscribe the active page or region. Write with `set()` or assignment on the UI thread. `peek()` returns a const reference without subscribing. Copy it to retain a snapshot. Call `notify()` after modifying a value through a mutable reference.
- `reactiveContent` retains the callback. Use its `body` argument and capture stable pointers or dimensions by value. A page-level read of the same signal also subscribes the page. For nested layouts use `.content(...)`. See the [state guide](../../docs/guides/state.md) and [order example](../../site/cases/reactive_regions.cpp).
- Copy callbacks and required values into event handlers. Capturing the temporary builder’s `this` or a reference to a compose-local object leaves dangling references after the statement or callback ends.

## Interaction Rules

- Use DSL events (`onClick`, `onPress`, `onRelease`, `onMove`, `onHover`) or `components::mouseArea`.
- For pure visual pointer-follow transforms, prefer Runtime binding (`.runtimePointerTransformFrom(...)` or `.runtimePointerTiltFrom(...)`) over `mouseArea.onMove(...)` state maps so hover movement does not recompose the component.
- Use `components::mouseArea(...).onMove(...)` only when the component needs callback-driven business state or visual state that Runtime cannot derive yet.
- Map pointer-local coordinates into normalized `[-0.5, 0.5]` values before applying `.rotateX(...)`, `.rotateY(...)`, or light offsets.
- Do not read GLFW/SDL state directly.
- Run animation frame callbacks only while an effect is active. See the conditional `.ticker` in `heart_switch.h`.

## Verification

1. Render two instances with distinct IDs. Check that a click changes only the intended instance. Verify that a temporary declaration, an explicit `.build()` and a cancelled builder produce one, one and zero roots respectively.
2. Use Gallery’s **Controls → more** panel for the existing button, heart and tilt examples. Test `cardSlider` or a newly added control in a target that actually composes it. Check light and dark themes, hover, press, focus where supported and resize behavior.
3. Gallery opts in to F12. Other windows default to off in Debug and Release. Set `app::DslAppConfig{}.layoutInspector(true)` for the main window or `app::DslWindowConfig{}.layoutInspector(true)` for each child that needs inspection. The setting is independent per window. `ui.enableLayoutInspector(sourceFor, starterFor)` supplies source callbacks during composition and cannot enable inspection by itself. See the [layout guide](../../docs/guides/layout.md#布局调试器).

Run the Gallery build and related tests from the repository root.

```sh
git diff --check
cmake -S . -B build -DEUI_BUILD_USER_APPS=ON -DEUI_BUILD_TEST_FIXTURES=ON
cmake --build build --config Release --target gallery desktop_controls gallery_source --parallel
ctest --test-dir build -C Release -R "^(desktop_controls|gallery_source)$" --output-on-failure
```

For changes to Vulkan shaders, update the sources under `core/render/vulkan/shaders/` and regenerate the corresponding `vulkan_*_shaders.h` files with `python scripts/generate_vulkan_shaders.py`. Verify the Vulkan build separately.

```sh
cmake -S . -B build-vulkan -DEUI_RENDER_BACKEND=vulkan -DEUI_BUILD_USER_APPS=ON
cmake --build build-vulkan --config Release --target gallery eui_check_vulkan_shaders --parallel
```
