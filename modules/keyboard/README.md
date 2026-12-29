# Keyboard Module

Responsibility:

- Provide a simple API to show, hide, and configure an on-screen keyboard.
- Offer light and night keyboard styles.
- Render keyboard layouts as EUI DSL/components rather than native widgets.
- Emit key/text actions back to the owning input field or application callback.

Link `eui::module_keyboard` and include `modules/keyboard/keyboard.h`. In `app::compose`, store the controller and its bound strings together. Each binding borrows a string that must stay alive at the same address.

```cpp
struct FormState {
    std::string name;
    modules::keyboard::KeyboardPanelController keyboard{{"name.input", name}};
};

auto* form = &ui.state<FormState>("form");
components::input(ui, "name.input").position(32, 32).size(260, 36)
    .placeholder("Name")
    .value(form->name)
    .onChange([form](const std::string& value) { form->name = value; });
form->keyboard.compose(ui, "keyboard", screen.width, screen.height);
```

The panel watches the bound input ids, opens when one is focused, writes text
back to the bound value, and owns the default bottom-center position, drag
handle, edge resize behavior, theme application, and layout switching.

Allow room for the keyboard below the input. See the [complete application](../../docs/guides/modules.md#使用模块) or build [examples/keyboard.cpp](examples/keyboard.cpp).
Enable `EUI_ENABLE_MODULES=ON` and `EUI_BUILD_APPS=ON`, then build target `keyboard`.
The `keyboard_module` unit test lives in `tests/` and requires
`EUI_BUILD_TEST_FIXTURES=ON`.
