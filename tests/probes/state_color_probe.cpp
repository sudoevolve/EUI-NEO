#include "components/theme.h"
#include "core/dsl_runtime.h"

#if defined(EUI_WINDOW_BACKEND_SDL2)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif
#if defined(EUI_RENDER_BACKEND_OPENGL)
#include <glad/glad.h>
#endif

#include <cmath>
#include <iostream>

int main() {
    core::render::initializeRenderBackendLoader();
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        return 1;
    }
#else
    if (!glfwInit()) {
        return 1;
    }
#endif
    core::window::WindowCreateRequest request;
    request.width = 160;
    request.height = 120;
    request.visible = false;
    request.renderApi = core::render::windowRenderApi();
    const auto window = core::window::createWindow(request);
    auto backend = core::render::createRenderBackend(window);
    if (!window || !backend || !backend->initialize()) {
        return 2;
    }
    int failures = 0;
    {
        core::render::ScopedRenderBackend active(*backend);
        core::dsl::Runtime runtime;
        runtime.initialize(window);
        for (bool dark : {false, true}) {
            const auto tokens = dark ? components::theme::dark() : components::theme::light();
            const auto normal = tokens.surface;
            const auto hover = tokens.surfaceHover;
            const auto pressed = tokens.surfaceActive;
            for (bool polygon : {false, true}) {
                for (int variant = 0; variant < 5; ++variant) {
                    core::queuePointerMotion(window, 150, 110, {}, {});
                    runtime.update(window, 0, 1, 1);
                    runtime.compose("state-colors", 160, 120, [&](auto& ui, const auto&) {
                        const auto configure = [&](auto builder) {
                            builder.position(10, 10)
                                .size(80, 80)
                                .color(normal)
                                .interactive()
                                .smoothStates(false);
                            if (variant == 0) {
                                builder.hoverColor(hover);
                            } else if (variant == 1) {
                                builder.pressedColor(pressed);
                            } else if (variant == 2) {
                                builder.hoverColor({1, 0, 0, 1})
                                    .states(normal, hover, pressed);
                            } else if (variant == 3) {
                                builder.pressedColor(pressed)
                                    .hoverColor(hover);
                            } else {
                                builder.pressedColor(pressed)
                                    .color(normal);
                            }
                            builder.build();
                        };
                        if (polygon) {
                            configure(ui.polygon("target")
                                .points({{0, 0}, {80, 0}, {80, 80}, {0, 80}}));
                        } else {
                            configure(ui.rect("target"));
                        }
                    });
                    const auto draw = [&](core::Color expected) {
                        runtime.update(window, .016f, 1, 1);
                        backend->beginFrame({window, core::window::nativeWindowInfo(window), 160, 120, 1});
                        runtime.render(160, 120, 1, tokens.background);
#if defined(EUI_RENDER_BACKEND_OPENGL)
                        unsigned char pixel[4]{};
                        glReadPixels(40, 79, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
                        if (std::abs(int(pixel[0]) - std::lround(expected.r * 255)) > 1 ||
                            std::abs(int(pixel[1]) - std::lround(expected.g * 255)) > 1 ||
                            std::abs(int(pixel[2]) - std::lround(expected.b * 255)) > 1) {
                            std::cerr << "state color mismatch: dark=" << dark << " polygon=" << polygon
                                      << " variant=" << variant << '\n';
                            ++failures;
                        }
#endif
                        backend->present();
                    };
                    draw(normal);
                    core::queuePointerMotion(window, 40, 40, {}, {});
                    draw(variant == 1 || variant == 4 ? normal : hover);
                    core::queuePointerButton(window, 40, 40, core::PointerButton::Left, core::PointerAction::Press, {});
                    draw(variant == 0 ? hover : pressed);
                    core::queuePointerButton(window, 40, 40, core::PointerButton::Left, core::PointerAction::Release, {});
                    draw(variant == 1 || variant == 4 ? normal : hover);
                    core::queuePointerMotion(window, 150, 110, {}, {});
                    draw(normal);
                }
            }
        }
        runtime.shutdown();
    }
    backend.reset();
    core::releaseInputQueue(window);
    core::window::destroyWindow(window);
#if defined(EUI_WINDOW_BACKEND_SDL2)
    SDL_Quit();
#else
    glfwTerminate();
#endif
    return failures ? 3 : 0;
}
