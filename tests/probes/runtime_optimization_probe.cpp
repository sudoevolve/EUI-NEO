#include "core/dsl_runtime.h"
#include "core/window/window_backend.h"
#if defined(EUI_RENDER_BACKEND_OPENGL)
#include <glad/glad.h>
#if defined(EUI_WINDOW_BACKEND_SDL2)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif
#include <iostream>
#include <vector>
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
    request.width = 640;
    request.height = 480;
    request.visible = false;
    auto window = core::window::createWindow(request);
    auto backend = core::render::createRenderBackend(window);
    if (!window || !backend || !backend->initialize())
        return 1;
    backend->makeCurrent();
    core::render::ScopedRenderBackend scope(*backend);
    core::TextPrimitive::setDefaultFontFiles(
        std::string(EUI_TEST_SOURCE_DIR) + "/assets/JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf", {});
    int failures = 0;
    const auto pixels = [&] {
        std::vector<unsigned char> p(640 * 480 * 4);
        glFinish();
        glReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, p.data());
        return p;
    };
    const auto compare = [&](const auto &a, const auto &b, const char *label) {
        int maxDelta = 0, changed = 0;
        for (std::size_t i = 0; i < a.size(); ++i) {
            int d = std::abs(int(a[i]) - int(b[i]));
            maxDelta = std::max(maxDelta, d);
            changed += d > 1;
        }
        if (changed) {
            std::cerr << label << " changed components=" << changed << " max=" << maxDelta << "\n";
            ++failures;
        }
    };
    std::vector<core::render::RoundedRectDrawCommand> rects;
    for (int i = 0; i < 80; ++i) {
        core::render::RoundedRectDrawCommand c;
        c.rect = {float(i % 10) * 61 + 2, float(i / 10) * 54 + 3, 55, 48};
        core::Transform t;
        t.rotate = (i % 5) * .04f;
        auto v = core::render::roundedRectGeometryVertices(c.rect, t, {}, false,
                                                           core::render::expandPrimitiveRect(c.rect, 4));
        c.vertices.assign(v.begin(), v.end());
        c.fillColor = {.2f, .3f + float(i % 4) * .1f, .8f, .8f};
        c.radius = 7;
        c.opacity = .7f;
        if (i % 3 == 0) {
            c.gradient.enabled = true;
            c.gradient.start = {1, .2f, .1f, .9f};
            c.gradient.end = {.1f, .4f, 1, .7f};
        }
        c.border = {2, {.8f, .2f, .7f, 1}};
        if (i % 7 == 0) {
            c.shadowPass = true;
            c.shadowBlur = 4;
        }
        rects.push_back(c);
    }
    const auto drawRects = [&](bool reference) {
        backend->beginFrame({window, core::window::nativeWindowInfo(window), 640, 480, 1});
        backend->ensureRenderCache(640, 480);
        backend->beginRenderCacheFrame(640, 480);
        backend->clear({.03f, .04f, .05f, 1});
        for (const auto &c : rects) {
            if (reference) {
                for (int tri = 0; tri < 2; ++tri) {
                    auto p = c;
                    p.vertices.assign(c.vertices.begin() + tri * 3, c.vertices.begin() + tri * 3 + 3);
                    backend->drawRoundedRect(p, 640, 480);
                }
            } else
                backend->drawRoundedRect(c, 640, 480);
        }
        backend->endRenderCacheFrame();
        backend->blitRenderCache(640, 480);
        return pixels();
    };
    compare(drawRects(true), drawRects(false), "instanced rectangle reference");
    unsigned char atlas[] = {255, 255, 255, 255};
    const auto drawText = [&](bool reference) {
        backend->beginFrame({window, core::window::nativeWindowInfo(window), 640, 480, 1});
        backend->beginRenderCacheFrame(640, 480);
        backend->clear({0, 0, 0, 1});
        for (int i = 0; i < 80; ++i) {
            float x = float(i % 10) * 55 + 2, y = float(i / 10) * 50 + 3;
            float v[] = {x, y, 0, 0, 0, x + 48, y,      1, 0, 0, x + 48, y + 44, 1, 1, 0,
                         x, y, 0, 0, 0, x + 48, y + 44, 1, 1, 0, x,      y + 44, 0, 1, 0};
            core::render::TextDrawCommand c;
            c.vertices = v;
            c.vertexFloatCount = 30;
            c.color = {float(i % 3) * .3f, .6f, .2f, .8f};
            c.grayAtlas = {core::render::TextAtlasPageKind::Gray, 2, 2, 2, 2, 1, 999, atlas};
            if (reference)
                backend->setScissor(i % 2 == 0, {0, 0, 640, 480}, 480);
            backend->drawText(c, 640, 480);
        }
        backend->setScissor(false, {}, 480);
        backend->endRenderCacheFrame();
        backend->blitRenderCache(640, 480);
        return pixels();
    };
    compare(drawText(true), drawText(false), "mixed color batch reference");
    {
        core::dsl::Runtime runtime;
        runtime.initialize(window);
        int tick = 0, clicks = 0;
        const auto compose = [&] {
            runtime.compose("oracle", 640, 480, [&](auto &ui, const auto &) {
                ui.stack("root")
                    .size(640, 480)
                    .clip()
                    .content([&] {
                        for (int i = 0; i < 160 - (tick % 3); ++i) {
                            float x = (i % 16) * 39.f, y = (i / 16) * 46.f;
                            if (i % 3 == 0)
                                ui.text("t" + std::to_string(i))
                                    .position(x, y)
                                    .size(80, 28)
                                    .text(std::string(tick % 2 ? "B" : "A") + std::to_string(i))
                                    .fontSize(14)
                                    .color({.8f, float(i % 5) * .15f, .9f, 1})
                                    .build();
                            else
                                ui.rect("r" + std::to_string(i))
                                    .position(x, y)
                                    .size(36, 38)
                                    .radius(5)
                                    .color({.1f, .4f, .7f, 1})
                                    .hoverColor({1, .2f, .3f, 1})
                                    .onClick([&] { ++clicks; })
                                    .build();
                        }
                    })
                    .build();
            });
        };
        const auto draw = [&] {
            backend->beginFrame({window, core::window::nativeWindowInfo(window), 640, 480, 1});
            runtime.render(640, 480, 1, {.02f, .03f, .04f, 1});
            return pixels();
        };
        compose();
        runtime.update(window, 0, 1, 1);
        draw();
        for (tick = 1; tick <= 90; ++tick) {
            if (tick % 9 == 0)
                compose();
            core::queuePointerMotion(window, 1 + (tick * 37) % 630, 1 + (tick * 53) % 470, {}, {});
            runtime.update(window, 1.f / 120, 1, 1);
            auto incremental = draw();
            runtime.requestFullPaint();
            auto full = draw();
            compare(incremental, full, "dirty/spatial/full reference");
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
    return failures ? 1 : 0;
}
#else
int main() { return 77; }
#endif
