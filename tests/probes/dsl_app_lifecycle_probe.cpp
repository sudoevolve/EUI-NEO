#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif


#include "eui_neo.h"
#include "eui/detail/dsl_app_impl.h"
#include "core/render/render_backend.h"
#include "core/window/window_backend.h"
#if defined(EUI_WINDOW_BACKEND_SDL2)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

#include <cstdio>
#include <vector>
#if defined(_WIN32)
#include <dwmapi.h>
#endif

namespace {
int starts = 0;
int shutdowns = 0;
int composes = 0;
bool startBeforeFirstCompose = false;
bool focusProbe = false;
bool requestEditorFocus = false;
bool focusedOverlay = false;
bool darkMode = false;
bool inspectorOpen = false;
eui::Signal<int> pageCount{0}, localCount{0};
int pageValue = -1, localValue = -1, localBuilds = 0;
#if defined(_WIN32)
WNDPROC previousWindowProc = nullptr;
std::vector<WPARAM> nonClientActivationEvents;

LRESULT CALLBACK observeNonClientActivation(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCACTIVATE) {
        nonClientActivationEvents.push_back(wParam);
    }
    return CallWindowProcW(previousWindowProc, hwnd, message, wParam, lParam);
}
#endif

bool require(bool condition, const char* message) {
    if (!condition)
        std::fprintf(stderr, "dsl_app_lifecycle_probe: %s\n", message);
    return condition;
}
}

namespace app {
const DslAppConfig& dslAppConfig() {
    static const auto config = DslAppConfig{}
                                   .title("DSL app lifecycle probe")
                                   .layoutInspector(true)
                                   .windowDarkMode([] { return darkMode; })
                                   .onStart([] { ++starts; })
                                   .onShutdown([] { ++shutdowns; });
    return config;
}

void compose(eui::Ui& ui, const eui::Screen&) {
    ++composes;
    inspectorOpen = ui.layoutInspectorOpen();
    pageValue = pageCount.get();
    ui.stack("counter").position(210, 0).size(100, 32).reactiveContent([](eui::Ui& body) {
        ++localBuilds;
        localValue = localCount.get();
        body.text("counter.value").size(100,32).text(std::to_string(localValue));
    });
    startBeforeFirstCompose = starts == 1;
    ui.text("lifecycle.probe").text("ready").build();
    ui.rect("theme.toggle").size(100, 30).onClick([] { darkMode = !darkMode; }).build();
    if (focusProbe) {
        if (requestEditorFocus) {
            ui.requestFocus("editor.hit");
            requestEditorFocus = false;
        }
        components::input(ui, "editor")
            .position(0, 100)
            .size(200, 40)
            .build();
        ui.rect("focus.request")
            .position(0, 40)
            .size(200, 40)
            .onClick([] {
                requestEditorFocus = true;
            })
            .build();
        focusedOverlay = ui.isFocused("editor.hit");
        if (focusedOverlay) {
            ui.rect("focus.overlay")
                .position(0, 160)
                .size(200, 40)
                .build();
        }
    }
}
} // namespace app

int main() {
    core::render::initializeRenderBackendLoader();
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        return 1;
#else
    if (!glfwInit())
        return 1;
#endif
    core::window::WindowCreateRequest request;
    request.width = 320;
    request.height = 240;
    request.title = "DSL app lifecycle probe";
    request.renderApi = core::render::windowRenderApi();
    auto window = core::window::createWindow(request);
    auto backend = core::render::createRenderBackend(window);
    int result = 0;
    bool initialized = false;
    if (!require(window && backend && backend->initialize(), "window backend initialization")) {
        result = 1;
    } else {
#if defined(_WIN32)
        const HWND hwnd = static_cast<HWND>(core::window::nativeWindowInfo(window).platformWindow);
        previousWindowProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(observeNonClientActivation)));
#endif
        backend->makeCurrent();
        core::render::ScopedRenderBackend scope(*backend);
        initialized = app::initialize(window);
        if (!require(initialized, "app initialization")) {
            result = 1;
        } else {
            if (!require(starts == 1 && composes == 0, "onStart did not run once before first compose") ||
                !require(app::update(window, 0, 320, 240, 1, 1, false), "initial app update") ||
                !require(composes == 1 && startBeforeFirstCompose, "first compose preceded onStart")) {
                result = 1;
            }
            const int initialComposes = composes;
#if defined(_WIN32)
            const std::size_t activationEventStart = nonClientActivationEvents.size();
            const WPARAM expectedActivation = GetForegroundWindow() == hwnd ? TRUE : FALSE;
#endif
            darkMode = true;
            if (!require(app::update(window, 0, 320, 240, 1, 1, false), "theme change did not request repaint") ||
                !require(composes == initialComposes + 1, "theme change did not recompose")) {
                result = 1;
            }
#if defined(_WIN32)
            if (!require(nonClientActivationEvents.size() >= activationEventStart + 2 &&
                         nonClientActivationEvents[nonClientActivationEvents.size() - 2] == FALSE &&
                         nonClientActivationEvents.back() == expectedActivation,
                         "theme change did not refresh the native frame activation state")) result = 1;
            BOOL nativeDark = FALSE;
            HRESULT themeStatus = DwmGetWindowAttribute(hwnd, 20, &nativeDark, sizeof(nativeDark));
            if (FAILED(themeStatus)) themeStatus = DwmGetWindowAttribute(hwnd, 19, &nativeDark, sizeof(nativeDark));
            if (!require(SUCCEEDED(themeStatus) && nativeDark, "native title bar did not switch to dark")) result = 1;
            DWORD nativeBorder = 0;
            const HRESULT borderStatus = DwmGetWindowAttribute(hwnd, 34, &nativeBorder, sizeof(nativeBorder));
            if (SUCCEEDED(borderStatus) &&
                !require(nativeBorder == RGB(56, 56, 60), "native window border did not switch to dark")) result = 1;
#endif
            darkMode = false;
            app::update(window, 0, 320, 240, 1, 1, false);
#if defined(_WIN32)
            nativeDark = TRUE;
            themeStatus = DwmGetWindowAttribute(hwnd, 20, &nativeDark, sizeof(nativeDark));
            if (FAILED(themeStatus)) themeStatus = DwmGetWindowAttribute(hwnd, 19, &nativeDark, sizeof(nativeDark));
            if (!require(SUCCEEDED(themeStatus) && !nativeDark, "native title bar did not switch to light")) result = 1;
            nativeBorder = 0;
            const HRESULT lightBorderStatus = DwmGetWindowAttribute(hwnd, 34, &nativeBorder, sizeof(nativeBorder));
            if (SUCCEEDED(lightBorderStatus) &&
                !require(nativeBorder == RGB(208, 208, 212), "native window border did not switch to light")) result = 1;
#endif
            core::queuePointerButton(window, 20, 15, core::PointerButton::Left, core::PointerAction::Press, {});
            core::queuePointerButton(window, 20, 15, core::PointerButton::Left, core::PointerAction::Release, {});
            app::update(window, 0, 320, 240, 1, 1, false);
#if defined(_WIN32)
            nativeDark = FALSE;
            themeStatus = DwmGetWindowAttribute(hwnd, 20, &nativeDark, sizeof(nativeDark));
            if (FAILED(themeStatus)) themeStatus = DwmGetWindowAttribute(hwnd, 19, &nativeDark, sizeof(nativeDark));
            if (!require(darkMode && SUCCEEDED(themeStatus) && nativeDark,
                         "input theme toggle did not immediately update the native title bar")) result = 1;
            nativeBorder = 0;
            const HRESULT inputBorderStatus = DwmGetWindowAttribute(hwnd, 34, &nativeBorder, sizeof(nativeBorder));
            if (SUCCEEDED(inputBorderStatus) &&
                !require(nativeBorder == RGB(56, 56, 60), "input theme toggle did not update the native window border")) result = 1;
#else
            if (!require(darkMode, "input theme toggle was not processed")) result = 1;
#endif
            focusProbe = true;
            app::update(window, 0, 320, 240, 1, 1, true);
            core::queuePointerButton(window, 20, 60, core::PointerButton::Left, core::PointerAction::Press, {});
            core::queuePointerButton(window, 20, 60, core::PointerButton::Left, core::PointerAction::Release, {});
            app::update(window, .016f, 320, 240, 1, 1, false);
            app::update(window, .016f, 320, 240, 1, 1, false);
            if (!require(focusedOverlay, "focus-dependent overlay waited for another input event")) {
                result = 1;
            }
            const auto stableComposes = composes;
            app::update(window, .016f, 320, 240, 1, 1, false);
            if (!require(composes == stableComposes, "focus-dependent composition did not settle")) {
                result = 1;
            }
            const int before = localBuilds;
            localCount = 1;
            localCount = 2;
            app::update(window, .016f, 320, 240, 1, 1, false);
            if (!require(localValue == 2 && localBuilds == before + 1 && composes == stableComposes,
                         "local signal failed to batch independently")) result = 1;
            pageCount.set(3);
            app::update(window, .016f, 320, 240, 1, 1, false);
            pageCount.set(3);
            app::update(window, .016f, 320, 240, 1, 1, false);
            if (!require(pageValue == 3 && composes == stableComposes + 1,
                         "page signal did not wake or repeated equal assignment")) result = 1;
            for (bool expected : {true, false}) {
                core::queueKeyInput(window, {core::InputKey::F12, core::KeyAction::Press, {}});
                app::update(window, 0, 320, 240, 1, 1, false);
                if (!require(inspectorOpen == expected, "config alone must enable F12 toggling")) result = 1;
            }
            app::openWindow(app::DslWindowConfig{}, app::compose);
            app::openWindow(app::DslWindowConfig{}.layoutInspector(true), app::compose);
            const auto children = app::consumeWindowRequests();
            if (!require(children.size() == 2 && !children[0].layoutInspector && children[1].layoutInspector,
                         "child inspector must be opt-in per window")) result = 1;
            app::shutdown();
            initialized = false;
            if (!require(shutdowns == 1, "onShutdown did not pair with onStart"))
                result = 1;
        }
    }
    if (initialized)
        app::shutdown();
    backend.reset();
    core::releaseInputQueue(window);
    core::window::destroyWindow(window);
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_Quit();
#else
    glfwTerminate();
#endif
    return result;
}
