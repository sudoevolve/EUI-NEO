#pragma once

#include "components/stage.h"

#if defined(SHOWCASE_HAS_PLOT)
#include "modules/plot/contour.h"
#include "modules/plot/plot.h"
#include "modules/plot/session.h"
#include "modules/plot/waveform.h"
#include "modules/plot/vector.h"
#include "modules/plot/export.h"
#include <filesystem>

namespace evolution {

namespace plot = modules::plot;

struct PlotPage {
    plot::PlotSession session;
    std::shared_ptr<plot::Plot> curve;
    std::shared_ptr<plot::Plot> contours;
    std::shared_ptr<plot::HeatmapPlot> heatmap;
    std::shared_ptr<plot::PolarPlot> polar;
    std::unique_ptr<plot::WaveformBuffer> acquisition;
    int mode = 0;
    int palette = 0;
    bool secondary = true;
    bool live = false;
    std::uint64_t blocks = 0;
    std::vector<std::uint8_t> samples;
    std::vector<plot::Series> originalSeries;
    std::vector<plot::Path> contourPaths;
    bool appearanceReady = false;
    bool previousLight = false;

    void prepare() {
        if (curve) {
            return;
        }
        curve = session.make<plot::Plot>();
        heatmap = session.make<plot::HeatmapPlot>();
        polar = session.make<plot::PolarPlot>();
        contours = session.make<plot::Plot>();

        std::vector<double> x(100000), y(100000), response(100000);
        for (std::size_t i = 0; i < x.size(); ++i) {
            x[i] = i * .0002;
            y[i] = std::sin(x[i] * 2.6) * std::exp(-x[i] * .035) + .08 * std::sin(x[i] * 45);
            response[i] = .5 * std::cos(x[i] * 1.6 + .5);
            if (i % 9001 == 0) {
                y[i] += .55;
            }
        }
        plot::Series a;
        a.name = "Measured / 100,000 samples";
        a.data = plot::Data(x, y);
        a.style.color = {.25f, .9f, .94f, 1};
        a.style.lineWidth = 2;
        plot::Series b;
        b.name = "Reference";
        b.data = plot::Data(x, response);
        b.style.color = {.65f, .48f, 1, 1};
        b.style.lineWidth = 2;
        originalSeries = {a, b};
        curve->setSeries(originalSeries);
        curve->setTitle("Drag / Wheel / Shift box / Ctrl measure");
        auto axes = curve->axes();
        axes.x.label = "Time";
        axes.x.unit = "s";
        axes.y.label = "Amplitude";
        curve->setAxes(axes);

        std::vector<double> angles, radius;
        for (int i = 0; i <= 1000; ++i) {
            const double t = i * 6.28318530718 / 1000;
            angles.push_back(t);
            radius.push_back(1.4 + .65 * std::cos(5 * t));
        }
        plot::Series rose;
        rose.name = "Directional response";
        rose.data = plot::Data(angles, radius);
        rose.style.color = {.3f, .9f, .95f, 1};
        rose.style.lineWidth = 2.4;
        polar->setSeries({rose});
        polar->setTitle("Polar coordinates / radians");

        std::vector<double> fieldValues;
        for (int row = 0; row < 72; ++row) {
            for (int col = 0; col < 96; ++col) {
                const double u = -3 + col * 6.0 / 95;
                const double v = -2 + row * 4.0 / 71;
                fieldValues.push_back(std::sin(u * u + v * v) * std::exp(-.13 * (u * u + v * v)));
            }
        }
        plot::ScalarField field(72, 96, fieldValues, {-3, 3}, {-2, 2},
                               plot::FieldOrigin::LowerLeft, plot::FieldSampling::GridPoints);
        heatmap->setField(field);
        heatmap->setTitle("Scalar field / pan + zoom + probe");
        applyPalette();

        std::vector<plot::Path> paths;
        const auto levels = plot::automaticContourLevels(field, 9);
        for (const auto& level : plot::marchingSquares(field, levels)) {
            for (const auto& segment : level.segments) {
                plot::Path path;
                path.points = {segment.from, segment.to};
                path.style.color = {.3f, .85f, .95f, 1};
                path.style.lineWidth = 1.5;
                paths.push_back(std::move(path));
            }
        }
        for (int row = -3; row <= 3; ++row) {
            for (int col = -4; col <= 4; ++col) {
                const double u = col * .62;
                const double v = row * .5;
                const double dx = -.1 * v;
                const double dy = .1 * u;
                plot::Path arrow;
                arrow.points = {{u, v}, {u + dx, v + dy}, {u + dx - .06, v + dy - .04}};
                arrow.style.color = {1, .66f, .34f, 1};
                arrow.style.lineWidth = 2;
                paths.push_back(std::move(arrow));
            }
        }
        contourPaths = std::move(paths);
        contours->setPaths(contourPaths);
        plot::Axes contourAxes;
        contourAxes.x.setRange({-3, 3});
        contourAxes.y.setRange({-2, 2});
        contours->setAxes(contourAxes);
        contours->setTitle("Marching squares / vector overlay");

        auto config = plot::WaveformBuffer::Config::forDuration(1, 10000, 2);
        acquisition = std::make_unique<plot::WaveformBuffer>(config);
        samples.resize(acquisition->blockBytes());
    }

    void applyPalette() {
        plot::ColorScale scale;
        scale.setColorMap(palette ? plot::ColorMap::Turbo : plot::ColorMap::Viridis);
        heatmap->setColorScale(scale);
    }

    void reset() {
        appearanceReady = false;
        live = false;
        mode = 0;
        secondary = true;
        palette = 0;
        blocks = 0;
        if (!curve) {
            return;
        }
        curve->setSeries(originalSeries);
        curve->resetView();
        resetContours();
        heatmap->resetView();
        applyPalette();
        acquisition = std::make_unique<plot::WaveformBuffer>(plot::WaveformBuffer::Config::forDuration(1, 10000, 2));
    }

    void acquire() {
        for (std::size_t i = 0; i < samples.size(); ++i) {
            const double t = (blocks * samples.size() + i) * .012;
            samples[i] = static_cast<std::uint8_t>(128 + 85 * std::sin(t) + 20 * std::sin(t * 3.1));
        }
        if (!acquisition->tryAppend(samples.data(), samples.size())) {
            presenter().notice = "采集块池出现背压，当前块未被接受。";
            live = false;
            return;
        }
        ++blocks;
        const auto snapshot = acquisition->snapshot();
        plot::Series line;
        line.name = "WaveformBuffer / generated local source";
        line.data = snapshot.channels.front();
        line.style.color = presenter().light ?
            std::array<float, 4>{.06f, .39f, .72f, 1} : std::array<float, 4>{.25f, .9f, .94f, 1};
        line.style.lineWidth = 2;
        curve->setSeries({line});
        curve->resetView();
    }

    void resetContours() {
        plot::Axes axes;
        axes.x.setRange({-3, 3});
        axes.y.setRange({-2, 2});
        contours->setAxes(axes);
    }

    void compose(eui::Ui& ui, float width, float height) {
        prepare();
        const auto colors = presenter().light ? plot::PlotStyle::light() : plot::PlotStyle::dark();
        curve->setStyle(colors);
        contours->setStyle(colors);
        heatmap->setStyle(colors);
        polar->setStyle(colors);
        if (!appearanceReady || previousLight != presenter().light) {
            auto series = curve->series();
            for (std::size_t i = 0; i < series.size(); ++i) {
                series[i].style.color = presenter().light ?
                    (i ? std::array<float, 4>{.48f, .19f, .72f, 1} : std::array<float, 4>{.06f, .39f, .72f, 1}) :
                    (i ? std::array<float, 4>{.65f, .48f, 1, 1} : std::array<float, 4>{.25f, .9f, .94f, 1});
            }
            curve->setSeries(std::move(series));
            auto rose = polar->series();
            rose.front().style.color = presenter().light ?
                std::array<float, 4>{.06f, .39f, .72f, 1} : std::array<float, 4>{.3f, .9f, .95f, 1};
            polar->setSeries(std::move(rose));
            auto paths = contourPaths;
            for (auto& path : paths) {
                if (presenter().light) {
                    path.style.color = path.style.color[0] > .9f ?
                        std::array<float, 4>{.72f, .31f, .04f, 1} : std::array<float, 4>{.06f, .39f, .72f, 1};
                }
            }
            contours->setPaths(std::move(paths));
            previousLight = presenter().light;
            appearanceReady = true;
        }
        const float toolbar = 44;
        ui.column("plot.page")
            .size(width, height)
            .gap(14)
            .content([&] {
                components::segmented(ui, "plot.mode")
                    .size(width, toolbar)
                    .theme(theme())
                    .items({"100k 曲线 / 采集", "标量热力图", "极坐标", "等值线 + 矢量"})
                    .selected(mode)
                    .onChange([this](int value) {
                        mode = value;
                        live = false;
                    })
                    .build();

                ui.row("plot.controls")
                    .size(width, 38)
                    .gap(10)
                    .content([&] {
                        button(ui, "plot.reset", "复位视图", 114, [this] {
                            curve->resetView();
                            resetContours();
                            heatmap->resetView();
                        });
                        if (mode == 0) {
                            button(ui, "plot.reference", secondary ? "隐藏参考曲线" : "显示参考曲线", 158, [this] {
                                if (curve->series().size() > 1) {
                                    secondary = !secondary;
                                    curve->setVisible(1, secondary);
                                }
                            });
                            button(ui, "plot.live", live ? "暂停采集" : "启动本地采集", 150, [this] {
                                live = !live;
                            }, true, 0xf04b);
                        }
                        if (mode == 1) {
                            button(ui, "plot.palette", "切换色图", 132, [this] {
                                palette = 1 - palette;
                                applyPalette();
                            }, true);
                        }
                        button(ui, "plot.svg", "曲线 SVG", 118, [this] {
                            exportCurve(false);
                        }, false, 0xf019);
                        button(ui, "plot.pdf", "曲线 PDF", 118, [this] {
                            exportCurve(true);
                        }, false, 0xf019);
                    })
                    .build();

                ui.stack("plot.viewport")
                    .size(width, height - 152)
                    .clip()
                    .content([&] {
                        if (mode == 0) {
                            curve->compose(ui, "plot.curve", width, height - 152);
                        } else if (mode == 1) {
                            heatmap->compose(ui, "plot.heatmap", width, height - 152);
                        } else if (mode == 2) {
                            polar->compose(ui, "plot.polar", width, height - 152);
                        } else {
                            contours->compose(ui, "plot.contours", width, height - 152);
                        }
                    })
                    .build();

                std::string status = "拖动平移  ·  滚轮缩放  ·  Shift 框选  ·  右键复位";
                if (mode == 0) {
                    if (auto hit = curve->probe()) {
                        status = "原始索引 " + std::to_string(hit->point.index) + "  /  X " +
                                 number(hit->point.data.x, 4) + "  Y " + number(hit->point.data.y, 4);
                    }
                    if (auto distance = curve->measurement()) {
                        status += "  /  测距 " + number(distance->distance, 4);
                    }
                }
                text(ui, "plot.status", status, width, 30, 15, cyan());
                if (live && mode == 0) {
                    ui.stack("plot.clock")
                        .size(0, 0)
                        .onTimer(.05f, [this] {
                            acquire();
                        })
                        .build();
                }
            })
            .build();
    }

    void exportCurve(bool pdf) {
        eui::platform::FileDialogOptions options;
        options.defaultFileName = pdf ? "eui-evolution.pdf" : "eui-evolution.svg";
        options.allowedExtensions = {pdf ? "pdf" : "svg"};
        const auto result = eui::platform::saveFileDialog(options);
        if (!result.selected()) {
            presenter().notice = result.error.empty() ? "已取消导出。" : result.error;
            return;
        }
        try {
            const auto scene = curve->exportScene(1280, 720);
            if (pdf) {
                plot::writePdf(scene, result.paths.front());
            } else {
                plot::writeSvg(scene, result.paths.front());
            }
            presenter().notice = "已导出曲线：" + result.paths.front();
        } catch (const std::exception& error) {
            presenter().notice = error.what();
        }
    }

    void shutdown() {
        live = false;
        session.shutdownHandler()();
    }
};

} // namespace evolution
#else
namespace evolution {
struct PlotPage {
    void compose(eui::Ui& ui, float width, float height) {
        panel(ui, "plot.unavailable", width, height, [&] {
            section(ui, "plot.module", "科学绘图模块未启用", "启用可选模块后，本页提供真实二维、热力图和极坐标交互。", width - 44);
            code(ui, "plot.configure", "cmake -S . -B build -DEUI_ENABLE_MODULES=ON -DEUI_ENABLE_PLOT=ON\ncmake --build build --config Release --target evolution_showcase", width - 44, 120);
        });
    }
    void shutdown() {}
};
}
#endif
