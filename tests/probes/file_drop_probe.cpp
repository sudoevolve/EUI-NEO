#include "core/dsl_runtime.h"
#include "core/input/input_state.h"
#include "core/window/window_backend.h"

#if defined(EUI_WINDOW_BACKEND_SDL2)
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include "core/input/sdl_file_drop.h"
#include "eui/dsl_app.h"
bool eui_test_sdl_input_event(SDL_Window*, const SDL_Event&, bool);
namespace app {
const DslAppConfig& dslAppConfig() { static const DslAppConfig config; return config; }
void compose(eui::Ui&, const eui::Screen&) {}
}
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

#include <cmath>
#include <iostream>

namespace {
int failures = 0;
void require(bool condition, const char* message) {
    if (!condition) { std::cerr << "file_drop_probe: " << message << '\n'; ++failures; }
}

void verifyRuntime(core::window::Handle window) {
    core::dsl::Runtime runtime;
    runtime.initialize(window);
    int elementDrops = 0, windowDrops = 0;
    bool overlay = false, disabled = false;
    core::FileDropEvent last;
    core::Rect bounds;
    runtime.setFileDropHandler([&](const core::FileDropEvent& event) { ++windowDrops; last = event; });
    const auto compose = [&] {
        runtime.compose("drop", 320.f, 240.f, [&](core::dsl::Ui& ui, const core::dsl::Screen&) {
            ui.rect("target").position(10.f, 20.f).size(100.f, 80.f).disabled(disabled)
                .onFileDrop([&](const core::FileDropEvent& event, const core::Rect& rect) {
                    ++elementDrops; last = event; bounds = rect;
                }).build();
            if (overlay) ui.rect("overlay").position(10.f, 20.f).size(100.f, 80.f)
                .zIndex(10).blockPointer().build();
        });
    };
    const auto update = [&](bool enabled = true) { runtime.update(window, 1.f / 60.f, 2.f, 2.f, enabled); };
    compose();
    core::queueFileDrop(window, 15.0, 25.0, {"目录/文件.txt", "folder"});
    update();
    require(elementDrops == 1 && windowDrops == 0 && last.hasPosition && last.x == 30.0 &&
        last.y == 50.0 && last.paths.size() == 2 && bounds.x == 20.f && bounds.y == 40.f &&
        bounds.width == 200.f && bounds.height == 160.f, "pixel coordinates or element dispatch failed");
    require(runtime.composeRequested(), "drop callback must request composition");
    core::queueFileDrop(window, 15.0, 25.0, {"unknown"}, false);
    update();
    require(elementDrops == 1 && windowDrops == 1 && !last.hasPosition && last.paths[0] == "unknown",
        "unknown position must reach only the window fallback");
    overlay = true;
    compose();
    core::queueFileDrop(window, 15.0, 25.0, {"blocked"});
    update();
    require(elementDrops == 1 && windowDrops == 1, "interactive overlay must consume drops");
    overlay = false;
    disabled = true;
    compose();
    core::queueFileDrop(window, 15.0, 25.0, {"disabled"});
    update();
    require(elementDrops == 1 && windowDrops == 2, "disabled element must not receive a drop");
    core::queueFileDrop(window, 1.0, 2.0, {"disabled-window"}, false);
    update(false);
    require(windowDrops == 2, "disabled window must cancel queued drops");
    runtime.shutdown(false);
}

#if defined(EUI_WINDOW_BACKEND_SDL2)
void verifySdl(SDL_Window* window) {
    require(!core::detail::sdlFileDropHasGlobalPosition("wayland") &&
        !core::detail::sdlFileDropHasGlobalPosition("dummy") &&
        !core::detail::sdlFileDropHasGlobalPosition(nullptr), "unsupported drivers must not use mouse caches");
    double x = 1.0, y = 1.0;
    require(!core::detail::sdlFileDropPosition(nullptr, x, y) && x == 0.0 && y == 0.0,
        "unknown position must not retain old coordinates");
    SDL_Event event{};
    event.drop.windowID = SDL_GetWindowID(window);
    const auto send = [&](Uint32 type, const char* path = nullptr, bool enabled = true) {
        event.type = type;
        event.drop.file = path ? SDL_strdup(path) : nullptr;
        eui_test_sdl_input_event(window, event, enabled);
    };
    const bool global = core::detail::sdlFileDropHasGlobalPosition(SDL_GetCurrentVideoDriver());
    int savedX = 0, savedY = 0, windowX = 0, windowY = 0;
    int dropX = 0, dropY = 0;
    if (global) {
        SDL_GetGlobalMouseState(&savedX, &savedY);
        SDL_GetWindowPosition(window, &windowX, &windowY);
        SDL_WarpMouseInWindow(window, 15, 20);
        // Move the OS cursor without pumping SDL: its cached position stays old.
        SDL_WarpMouseGlobal(windowX + 175, windowY + 120);
        // A locked desktop may report success without actually moving the cursor.
        // Compare with the observed global position, including when warping failed.
        SDL_GetGlobalMouseState(&dropX, &dropY);
    }
    send(SDL_DROPBEGIN);
    send(SDL_DROPFILE, "first.txt");
    send(SDL_DROPFILE, "目录/second.txt");
    send(SDL_DROPCOMPLETE);
    const auto drops = core::consumeFileDropInput(window, 2.f);
    require(drops.size() == 1 && drops[0].paths == std::vector<std::string>({"first.txt", "目录/second.txt"}),
        "SDL must aggregate and own the complete path batch");
    if (drops.size() == 1) {
        require(drops[0].hasPosition == global, "SDL position capability was not preserved");
        if (global) require(std::abs(drops[0].x - 2.0 * (dropX - windowX)) < 1.0 &&
                            std::abs(drops[0].y - 2.0 * (dropY - windowY)) < 1.0,
            "SDL used its stale mouse cache instead of target-window global coordinates");
    }
    if (global) SDL_WarpMouseGlobal(savedX, savedY);
    send(SDL_DROPBEGIN);
    send(SDL_DROPFILE, "cancelled.txt");
    SDL_Event lost{};
    lost.type = SDL_WINDOWEVENT;
    lost.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    eui_test_sdl_input_event(window, lost, true);
    send(SDL_DROPCOMPLETE);
    require(core::consumeFileDropInput(window).empty(), "focus loss must clear partial SDL batches");
    send(SDL_DROPBEGIN);
    send(SDL_DROPFILE, "disabled.txt", false);
    send(SDL_DROPCOMPLETE, nullptr, false);
    require(core::consumeFileDropInput(window).empty(), "disabled SDL input must discard paths");
}
#endif
} // namespace

int main() {
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return 1;
#else
    if (glfwInit() != GLFW_TRUE) return 1;
#endif
    core::window::WindowCreateRequest request;
    request.width = 320;
    request.height = 240;
    request.title = "File Drop Probe";
    request.visible = false;
#if defined(EUI_RENDER_BACKEND_VULKAN)
    request.renderApi = core::window::RenderApi::Vulkan;
#else
    request.renderApi = core::window::RenderApi::OpenGL;
#endif
    const auto window = core::window::createWindow(request);
    if (!window) return 2;
    verifyRuntime(window);
#if defined(EUI_WINDOW_BACKEND_SDL2)
    verifySdl(static_cast<SDL_Window*>(window));
#endif
    core::releaseInputQueue(window);
    core::window::destroyWindow(window);
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_Quit();
#else
    glfwTerminate();
#endif
    return failures == 0 ? 0 : 3;
}
