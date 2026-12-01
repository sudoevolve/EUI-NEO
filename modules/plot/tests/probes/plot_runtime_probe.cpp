#include "modules/plot/contour.h"
#include "modules/plot/plot.h"
#include "modules/plot/vector.h"
#include "core/dsl_runtime.h"
#include "core/render/render_backend.h"
#include "core/window/window_backend.h"

#include <glad/glad.h>
#if defined(EUI_WINDOW_BACKEND_SDL2)
#define SDL_MAIN_HANDLED
#include <SDL.h>
#else
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void near(double actual, double expected) {
    require(std::abs(actual - expected) < 1e-6, "view numeric mismatch");
}
} // namespace
int main() {
    using namespace modules::plot;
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
    request.width = 800;
    request.height = 600;
    request.title = "Plot runtime probe";
    request.renderApi = core::window::RenderApi::OpenGL;
    const auto window = core::window::createWindow(request);
    auto backend = core::render::createRenderBackend(window);
    if (!window || !backend || !backend->initialize())
        return 2;
    int result = 0;
    {
        backend->makeCurrent();
        core::render::ScopedRenderBackend scope(*backend);
        core::dsl::Runtime runtime;
        runtime.initialize(window);
        try {
            Renderer renderer;
            Batch triangle{{{0, 0}, {100, 0}, {0, 100}}, {1, 0, 0, 1}};
            glEnable(GL_SCISSOR_TEST);
            glScissor(1, 2, 3, 4);
            glViewport(7, 8, 120, 130);
            renderer.render({triangle}, 100, 100);
            GLint viewport[4]{};
            glGetIntegerv(GL_VIEWPORT, viewport);
            require(viewport[0] == 7 && viewport[1] == 8 && viewport[2] == 120 && viewport[3] == 130,
                    "GL viewport leaked");
            require(glIsEnabled(GL_SCISSOR_TEST), "GL scissor enable leaked");
            glDisable(GL_SCISSOR_TEST);
            GLuint readback = 0;
            glGenFramebuffers(1, &readback);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, readback);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                   renderer.image()->descriptor().texture, 0);
            unsigned char pixel[4]{};
            glReadPixels(10, 89, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            require(pixel[0] > 240 && pixel[1] < 10 && pixel[2] < 10, "triangle pixel mismatch");
            glReadPixels(90, 9, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            require(pixel[0] < 30 && pixel[1] < 30 && pixel[2] < 30, "outside triangle pixel mismatch");
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
            glDeleteFramebuffers(1, &readback);
            renderer.release();
            {
                Plot themed;
                PolarPlot polar;
                HeatmapPlot heatmap;
                heatmap.setField(ScalarField(2, 2, {0, 1, 1, 0}, {-1, 1}, {-1, 1}));
                Axes expanded;
                expanded.x.setRange({-2, 2});
                expanded.y.setRange({-2, 2});
                heatmap.setAxes(expanded);
                const auto verifyTheme = [&](auto& chart) {
                    chart.setTitle("Theme");
                    for (const auto colors : {PlotStyle::light(), PlotStyle::dark()}) {
                        chart.setStyle(colors);
                        core::dsl::Ui* current = nullptr;
                        const auto composeTheme = [&] {
                            runtime.compose("theme", 400, 300, [&](auto& ui, const auto&) {
                                current = &ui;
                                chart.compose(ui, "chart", 400, 300);
                            });
                        };
                        composeTheme();
                        const auto* title = current->find("chart.title");
                        require(title && title->textColor.r == colors.text[0] && title->textColor.g == colors.text[1],
                                "plot title ignored theme colors");
                        const auto* data = current->find("chart.data");
                        const auto descriptor = data->gpuImage->descriptor();
                        std::vector<unsigned char> pixels(descriptor.width * descriptor.height * 4);
                        GLint previous = 0;
                        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
                        glBindTexture(GL_TEXTURE_2D, descriptor.texture);
                        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
                        glBindTexture(GL_TEXTURE_2D, previous);
                        const auto offset = (3 * descriptor.width + 3) * 4;
                        require(std::abs(int(pixels[offset]) - std::lround(colors.background[0] * 255)) <= 1 &&
                                std::abs(int(pixels[offset + 1]) - std::lround(colors.background[1] * 255)) <= 1,
                                "plot texture kept dark background after theme change");
                        const auto revision = data->gpuImageRevision;
                        chart.setStyle(colors);
                        composeTheme();
                        require(current->find("chart.data")->gpuImageRevision == revision,
                                "unchanged plot style redrew texture");
                    }
                    chart.releaseGpu();
                };
                verifyTheme(themed);
                verifyTheme(polar);
                verifyTheme(heatmap);
            }
            Axes pixelAxes;
            pixelAxes.x.setRange({0, 10});
            pixelAxes.y.setRange({-2, 2});
            for (const auto kind : {Graph::Line, Graph::Scatter, Graph::Step, Graph::Stem, Graph::Bar,
                                    Graph::Area, Graph::ErrorBars, Graph::Band}) {
                Series shape;
                shape.data = Data({1, 3, 7, 9}, {-1, 1, -1, 1});
                shape.graph = kind;
                shape.lower = {0.2, 0.2, 0.2, 0.2};
                shape.upper = {0.8, 0.8, 0.8, 0.8};
                renderer.render({{tessellate(shape, pixelAxes, {0, 0, 100, 100}), {1, 0, 0, 1}}}, 100, 100);
                glGenFramebuffers(1, &readback);
                glBindFramebuffer(GL_READ_FRAMEBUFFER, readback);
                glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                       renderer.image()->descriptor().texture, 0);
                std::vector<unsigned char> pixels(100 * 100 * 4);
                glReadPixels(0, 0, 100, 100, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
                std::size_t red = 0;
                for (std::size_t i = 0; i < pixels.size(); i += 4)
                    red += pixels[i] > 240 && pixels[i + 1] < 10;
                require(red > 0, "graph produced no pixels");
                glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
                glDeleteFramebuffers(1, &readback);
            }
            PolarAxes polarAxes;
            polarAxes.setAngleUnit(AngleUnit::Degrees);
            polarAxes.radius.setRange({0, 1});
            Series polarShape;
            polarShape.data = Data({0, 90, 180, 270}, {1, 1, 1, 1});
            for (const auto kind : {Graph::Line, Graph::Scatter}) {
                polarShape.graph = kind;
                renderer.render({{polarTessellate(polarShape, polarAxes, {0, 0, 100, 100}), {1, 0, 0, 1}}},
                                100, 100);
                glGenFramebuffers(1, &readback);
                glBindFramebuffer(GL_READ_FRAMEBUFFER, readback);
                glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                       renderer.image()->descriptor().texture, 0);
                std::vector<unsigned char> pixels(100 * 100 * 4);
                glReadPixels(0, 0, 100, 100, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
                std::size_t red = 0;
                for (std::size_t i = 0; i < pixels.size(); i += 4)
                    red += pixels[i] > 240 && pixels[i + 1] < 10;
                require(red > 0, "polar graph produced no pixels");
                glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
                glDeleteFramebuffers(1, &readback);
            }
            ColorScale heatmapScale;
            heatmapScale.setRange({0, 1});
            ScalarField heatmapField(2, 2, {0, 0, 0, 0});
            std::vector<Batch> heatmapBatches;
            for (const auto& tile : heatmapTiles(heatmapField, heatmapScale, {0, 0, 75, 100}))
                heatmapBatches.push_back({tile.vertices, tile.color});
            for (auto tile : colorbarTiles(heatmapScale, {0, 0, 10, 100}, 8)) {
                for (auto& vertex : tile.vertices)
                    vertex.x += 80;
                heatmapBatches.push_back({tile.vertices, tile.color});
            }
            renderer.render(heatmapBatches, 100, 100);
            glGenFramebuffers(1, &readback);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, readback);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                   renderer.image()->descriptor().texture, 0);
            std::vector<unsigned char> heatmapPixels(100 * 100 * 4);
            glReadPixels(0, 0, 100, 100, GL_RGBA, GL_UNSIGNED_BYTE, heatmapPixels.data());
            for (std::size_t segment = 0; segment < 8; ++segment) {
                const double fraction = (segment + .5) / 8;
                const auto expected = heatmapScale.map(fraction);
                const auto row = static_cast<std::size_t>(fraction * 100);
                const auto offset = (row * 100 + 85) * 4;
                for (std::size_t channel = 0; channel < 4; ++channel)
                    require(std::abs(int(heatmapPixels[offset + channel]) -
                                     int(std::lround(expected[channel] * 255))) <= 1,
                            "colorbar pixel differs from mapped segment color");
            }
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
            glDeleteFramebuffers(1, &readback);
            Axes fieldAxes;
            fieldAxes.x.setRange({0, 2});
            fieldAxes.y.setRange({0, 2});
            const RectilinearField rectilinear({0, 1, 2}, {0, 2}, {0, 0.5, 1, 0.25, 0.75, 1});
            const TriangulatedField triangulated({{0, 0}, {2, 0}, {0, 2}}, {0, 0.5, 1}, {{0, 1, 2}});
            std::vector<Batch> fieldBatches;
            for (const auto& tile : rectilinearTiles(rectilinear, heatmapScale, fieldAxes, {0, 0, 100, 100}))
                fieldBatches.push_back({tile.vertices, tile.color});
            for (const auto& tile : triangulatedTiles(triangulated, heatmapScale, fieldAxes, {0, 0, 100, 100}))
                fieldBatches.push_back({tile.vertices, tile.color});
            renderer.render(fieldBatches, 100, 100);
            glGenFramebuffers(1, &readback);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, readback);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                   renderer.image()->descriptor().texture, 0);
            glReadPixels(50, 50, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            require(pixel[0] > 30 || pixel[1] > 30 || pixel[2] > 30, "grid field produced no pixel");
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
            glDeleteFramebuffers(1, &readback);
            const RectilinearField vectorX({0, 1, 2}, {0, 1, 2}, {1, 1, 1, 1, 1, 1, 1, 1, 1});
            const RectilinearField vectorY({0, 1, 2}, {0, 1, 2}, {0, 0, 0, 0, 0, 0, 0, 0, 0});
            const VectorField vectorField(vectorX, vectorY);
            Axes vectorAxes;
            vectorAxes.x.setRange({0, 2});
            vectorAxes.y.setRange({0, 2});
            std::vector<Batch> vectorBatches;
            vectorBatches.push_back({arrowGeometry(vectorArrows(vectorField, 0.2), vectorAxes, {0, 0, 100, 100}),
                                     {1, 0.8f, 0.1f, 1}});
            vectorBatches.push_back(
                {streamlineGeometry(streamlines(vectorField, {{0.5, 1}}, 0.2, 4, 1e-12, false)[0], vectorAxes,
                                     {0, 0, 100, 100}),
                 {0.1f, 0.8f, 1, 1}});
            renderer.render(vectorBatches, 100, 100);
            glGenFramebuffers(1, &readback);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, readback);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                   renderer.image()->descriptor().texture, 0);
            glReadPixels(50, 50, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            require(pixel[0] > 30 || pixel[1] > 30 || pixel[2] > 30, "vector field produced no pixel");
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
            glDeleteFramebuffers(1, &readback);
            ScalarField contourRenderField(2, 2, {0, 0, 1, 1}, {0, 1}, {0, 1}, FieldOrigin::LowerLeft,
                                           FieldSampling::GridPoints);
            Axes contourAxes;
            contourAxes.x.setRange({0, 1});
            contourAxes.y.setRange({0, 1});
            Style fillStyle;
            fillStyle.color = {1, 0, 0, 1};
            std::vector<Batch> contourBatches;
            const auto contourBands = filledContours(contourRenderField, {0.5});
            for (const auto& triangle : contourBands[0].triangles) {
                const auto vertices =
                    pathGeometry({triangle[0], triangle[1], triangle[2]}, fillStyle, true, true, contourAxes,
                                 {0, 0, 100, 100});
                require(!vertices.empty(), "filled contour produced no vertices");
                contourBatches.push_back({vertices, fillStyle.color});
            }
            Style contourStyle;
            contourStyle.color = {1, 1, 1, 1};
            const auto contourLines = marchingSquares(contourRenderField, {0.5});
            for (const auto& segment : contourLines[0].segments)
                contourBatches.push_back(
                    {pathGeometry({segment.from, segment.to}, contourStyle, false, false, contourAxes, {0, 0, 100, 100}),
                     contourStyle.color});
            renderer.render(contourBatches, 100, 100);
            glGenFramebuffers(1, &readback);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, readback);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                   renderer.image()->descriptor().texture, 0);
            std::vector<unsigned char> contourPixels(100 * 100 * 4);
            glReadPixels(0, 0, 100, 100, GL_RGBA, GL_UNSIGNED_BYTE, contourPixels.data());
            std::size_t contourFill = 0;
            unsigned char maxRed = 0;
            unsigned char maxGreen = 0;
            for (std::size_t index = 0; index < contourPixels.size(); index += 4) {
                contourFill += contourPixels[index] > 240 && contourPixels[index + 1] < 10;
                maxRed = std::max(maxRed, contourPixels[index]);
                maxGreen = std::max(maxGreen, contourPixels[index + 1]);
            }
            require(contourFill > 0,
                    ("filled contour produced no pixel: r=" + std::to_string(maxRed) +
                     " g=" + std::to_string(maxGreen))
                        .c_str());
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
            glDeleteFramebuffers(1, &readback);
            // 缺失样本两侧可见，中间必须保持背景色。
            Series gap;
            gap.data = Data({0, 3, 5, 7, 10}, {0, 0, std::numeric_limits<double>::quiet_NaN(), 0, 0});
            gap.style.lineWidth = 3;
            renderer.render({{tessellate(gap, pixelAxes, {0, 0, 100, 100}), {1, 0, 0, 1}}}, 100, 100);
            glGenFramebuffers(1, &readback);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, readback);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                   renderer.image()->descriptor().texture, 0);
            glReadPixels(50, 50, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            require(pixel[0] < 30, "NaN gap bridged");
            glReadPixels(1, 50, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            require(pixel[0] > 240, "left edge lost");
            glReadPixels(98, 50, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
            require(pixel[0] > 240, "right edge lost");
            glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
            glDeleteFramebuffers(1, &readback);
            for (int i = 0; i < 32; ++i) {
                renderer.render({triangle}, 100 + i % 2, 100);
                const GLuint texture = renderer.image()->descriptor().texture;
                renderer.release();
                glFinish();
                require(!glIsTexture(texture), "plot texture leaked after release");
            }

            Plot plot;
            Series line;
            line.data = Data({0, 0.2, 1}, {-1, 1, -1});
            plot.setSeries({line});
            Axes axes;
            axes.x.setRange({0, 1});
            axes.y.setRange({-1, 1});
            plot.setAxes(axes);
            core::dsl::Ui* ui = nullptr;
            const auto compose = [&](float dpi) {
                runtime.compose("plot", 400, 300, [&](core::dsl::Ui& value, const core::dsl::Screen&) {
                    ui = &value;
                    plot.compose(value, "chart", 400, 300, dpi);
                });
            };
            for (const float dpi : {1.f, 2.f}) {
                plot.setAxes(axes);
                compose(dpi);
                runtime.update(window, 0.016f, 1, dpi);
                const auto frame = ui->find("chart.input")->frame;
                const double x = (frame.x + frame.width / 2) * dpi, y = (frame.y + frame.height / 2) * dpi;
                core::queuePointerButton(window, x, y, core::PointerButton::Left, core::PointerAction::Press,
                                         {});
                runtime.update(window, 0.016f, 1, dpi);
                compose(dpi);
                core::queuePointerMotion(window, x + frame.width * 0.1 * dpi, y, core::PointerButton::Left,
                                         {});
                runtime.update(window, 0.016f, 1, dpi);
                near(plot.axes().x.range().min, -0.1);
                compose(dpi);
                core::queuePointerButton(window, 900, 700, core::PointerButton::Left,
                                         core::PointerAction::Release, {});
                runtime.update(window, 0.016f, 1, dpi);
                core::queuePointerMotion(window, x, y, {}, {});
                runtime.update(window, 0.016f, 1, dpi);
                near(plot.axes().x.range().min, -0.1);
                core::queueScrollInput(window, 0, 1);
                runtime.update(window, 0.016f, 1, dpi);
                const auto zoomed = plot.axes().x.range();
                near(zoomed.max - zoomed.min, std::exp(-0.12));
                near((zoomed.min + zoomed.max) / 2, 0.4);
                core::queueScrollInput(window, 0, -1);
                runtime.update(window, 0.016f, 1, dpi);
                near(plot.axes().x.range().min, -0.1);
                plot.setEnabled(false);
                compose(dpi);
                core::queuePointerButton(window, x, y, core::PointerButton::Left, core::PointerAction::Press,
                                         {});
                core::queuePointerMotion(window, x + 50, y, core::PointerButton::Left, {});
                core::queuePointerButton(window, x + 50, y, core::PointerButton::Left,
                                         core::PointerAction::Release, {});
                runtime.update(window, 0.016f, 1, dpi);
                near(plot.axes().x.range().min, -0.1);
                plot.setEnabled(true);
            }
            plot.setAxes(axes);
            compose(1);
            runtime.update(window, 0.016f, 1, 1);
            const auto box = ui->find("chart.input")->frame;
            core::KeyModifiers shift;
            shift.shift = true;
            core::queuePointerButton(window, box.x + box.width * 0.25, box.y + box.height * 0.25,
                                     core::PointerButton::Left, core::PointerAction::Press, shift);
            runtime.update(window, 0.016f, 1, 1);
            compose(1);
            core::queuePointerMotion(window, box.x + box.width * 0.75, box.y + box.height * 0.75,
                                     core::PointerButton::Left, shift);
            runtime.update(window, 0.016f, 1, 1);
            compose(1);
            core::queuePointerButton(window, box.x + box.width * 0.75, box.y + box.height * 0.75,
                                     core::PointerButton::Left, core::PointerAction::Release, shift);
            runtime.update(window, 0.016f, 1, 1);
            near(plot.axes().x.range().min, 0.25);
            near(plot.axes().x.range().max, 0.75);
            near(plot.axes().y.range().min, -0.5);
            near(plot.axes().y.range().max, 0.5);
            compose(1);
            runtime.update(window, 0.016f, 1, 1);
            backend->beginFrame({window, core::window::nativeWindowInfo(window), 800, 600, 1});
            runtime.render(800, 600, 1);
            backend->present();
            require(glGetError() == GL_NO_ERROR, "OpenGL error");
            const auto revision = ui->find("chart.data")->gpuImageRevision;
            compose(1);
            require(ui->find("chart.data")->gpuImageRevision == revision, "idle re-rendered plot");
            plot.releaseGpu();
            runtime.shutdown();
            glFinish();
            std::cout
                << "plot_runtime_probe: pixels, state, DPI, capture, recompose, disabled, idle passed\n";
        } catch (const std::exception& error) {
            std::cerr << "plot_runtime_probe: " << error.what() << '\n';
            result = 1;
            runtime.shutdown();
        }
    }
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
