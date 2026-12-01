#pragma once

#include "pages/plot_2d.h"

#if defined(SHOWCASE_HAS_PLOT)
#include "modules/plot/plot3d.h"
#include "modules/plot/volume.h"

namespace evolution {

struct SpatialPage {
    plot::PlotSession session;
    std::shared_ptr<plot::Plot3D> viewport;
    std::shared_ptr<plot::VolumeData> volume;
    int mode = 0;
    float parameter = .35f;
    bool dirty = true;
    bool lighting = true;
    bool turbo = true;
    int previousMode = -1;

    void prepare() {
        if (viewport) {
            return;
        }
        plot::RenderSettings3D settings;
        settings.volumeStep = .065;
        settings.maxStepsPerRay = 512;
        viewport = session.make<plot::Plot3D>(settings);

        plot::VolumeLayout layout{{24, 24, 24}, {2.0 / 23, 2.0 / 23, 2.0 / 23}, {-1, -1, -1}};
        auto values = std::make_shared<std::vector<double>>();
        values->reserve(layout.sampleCount());
        for (int z = 0; z < 24; ++z) {
            for (int y = 0; y < 24; ++y) {
                for (int x = 0; x < 24; ++x) {
                    const double u = -1 + x * 2.0 / 23;
                    const double v = -1 + y * 2.0 / 23;
                    const double w = -1 + z * 2.0 / 23;
                    const double a = (u + .26) * (u + .26) + v * v + w * w;
                    const double b = (u - .4) * (u - .4) + (v - .1) * (v - .1) + w * w;
                    values->push_back(std::exp(-5 * a) + .65 * std::exp(-10 * b));
                }
            }
        }
        volume = std::make_shared<plot::VolumeData>(layout, values);
    }

    plot::Object3D object(plot::Geometry3D geometry, bool scalar = true) {
        plot::Object3D result;
        result.geometry = std::make_shared<plot::Geometry3D>(std::move(geometry));
        result.material.color = {.3f, .8f, 1.f, 1};
        result.material.scalarColors = scalar;
        result.material.lighting = lighting;
        result.material.radius = .022;
        return result;
    }

    void updateScene() {
        plot::Scene3D scene;
        scene.bounds = {{-1.6, -1.6, -1.1}, {1.6, 1.6, 1.1}};
        if (mode == 0) {
            std::vector<double> x, y, values;
            for (int i = 0; i < 40; ++i) {
                x.push_back(-1.5 + i * 3.0 / 39);
                y.push_back(x.back());
            }
            for (const double v : y) {
                for (const double u : x) {
                    values.push_back(.65 * std::cos(2.6 * (u * u + v * v)) * std::exp(-.2 * (u * u + v * v)));
                }
            }
            scene.objects.push_back(object(plot::surface3D({x, y, values})));
        } else if (mode == 1) {
            std::vector<double> x, y, z;
            for (int i = 0; i < 340; ++i) {
                const double t = i * .07;
                x.push_back(std::cos(t) * (.75 + .2 * std::sin(t * 3)));
                y.push_back(std::sin(t) * (.75 + .2 * std::sin(t * 3)));
                z.push_back(-1 + i * 2.0 / 339);
            }
            scene.objects.push_back(object(plot::curve3D(x, y, z), false));
        } else if (mode == 2) {
            scene.bounds = volume->layout().bounds();
            plot::SlicePlane plane{{-1, -1, parameter * 2 - 1}, {1, 0, 0}, {0, 1, 0}, 2, 2, 36, 36};
            auto slice = object(plot::volumeSlice(*volume, plane));
            slice.material.lighting = false;
            scene.objects.push_back(slice);
        } else if (mode == 3) {
            scene.bounds = volume->layout().bounds();
            scene.objects.push_back(object(plot::isoSurface(*volume, std::max(.08f, parameter))));
        } else {
            scene.bounds = volume->layout().bounds();
            auto layer = std::make_shared<plot::VolumeLayer>();
            layer->data = volume;
            layer->transfer = plot::TransferFunction({
                {0, {0, 0, 0, 0}},
                {.15, {.08f, .25f, .8f, .01f}},
                {.5, {.1f, .85f, 1, .13f}},
                {1.3, {1, .4f, .1f, .55f}}
            });
            layer->referenceStep = .08;
            scene.volume = layer;
        }
        viewport->setScene(std::move(scene));
        if (mode != previousMode) {
            viewport->resetView();
            previousMode = mode;
        }
        auto view = viewport->view();
        view.colorScale.setColorMap(turbo ? plot::ColorMap::Turbo : plot::ColorMap::Viridis);
        view.colorScale.setRange(mode == 0 ? plot::Range{-.7, .7} : plot::Range{0, 1.3});
        viewport->setView(view);
        dirty = false;
    }

    void compose(eui::Ui& ui, float width, float height) {
        prepare();
        viewport->setStyle(presenter().light ? plot::PlotStyle::light() : plot::PlotStyle::dark());
        if (dirty) {
            updateScene();
        }
        const float inspector = std::min(286.f, width * .27f);
        const float canvas = width - inspector - 20;

        ui.column("spatial.page")
            .size(width, height)
            .gap(18)
            .content([&] {
                components::segmented(ui, "spatial.mode")
                    .size(width, 44)
                    .theme(theme())
                    .items({"三维曲面", "空间曲线", "体切片", "等值面", "体绘制"})
                    .selected(mode)
                    .onChange([this](int value) {
                        mode = value;
                        dirty = true;
                    })
                    .build();
                ui.row("spatial.columns")
                    .size(width, height - 62)
                    .gap(20)
                    .content([&] {
                        ui.stack("spatial.viewport")
                            .size(canvas, height - 62)
                            .clip()
                            .content([&] {
                                viewport->compose(ui, "spatial.plot", canvas, height - 62, mode == 4 ? .7 : 1);
                            })
                            .build();

                        panel(ui, "spatial.inspector", inspector, height - 62, [&] {
                            badge(ui, "spatial.badge", "REAL 3D VIEWPORT", inspector - 44);
                            text(ui, "spatial.heading", "旋转它。靠近它。", inspector - 44, 30, 20, theme().text);
                            paragraph(ui, "spatial.controls", "拖动旋转\nShift + 拖动平移\n滚轮缩放 / 右键复位", inspector - 44, 90, 15, muted());
                            text(ui, "spatial.param.label", mode == 2 ? "切片位置" : "等值面阈值", inspector - 44, 28, 15, theme().text);
                            components::slider(ui, "spatial.parameter")
                                .size(inspector - 44, 36)
                                .theme(theme())
                                .range(.08f, .92f)
                                .value(parameter)
                                .onChange([this](float value) {
                                    parameter = value;
                                    if (mode == 2 || mode == 3) {
                                        dirty = true;
                                    }
                                })
                                .build();
                            text(ui, "spatial.param.value", number(parameter, 3), inspector - 44, 26, 19, cyan());
                            button(ui, "spatial.palette", "切换色图", inspector - 44, [this] {
                                turbo = !turbo;
                                dirty = true;
                            });
                            button(ui, "spatial.reset", "复位相机", inspector - 44, [this] {
                                viewport->resetView();
                            });
                            button(ui, "spatial.export", "导出当前视图 PNG", inspector - 44, [this] {
                                exportImage();
                            }, true, 0xf019);
                            paragraph(ui, "spatial.engine", "OpenGL 支持三维 GPU 路径；Vulkan 三维/体数据使用 CPU 参考渲染。体绘制可能比曲面更耗时。",
                                      inspector - 44, 112, 13, muted());
                        });
                    })
                    .build();
            })
            .build();
    }

    void exportImage() {
        eui::platform::FileDialogOptions options;
        options.defaultFileName = "eui-spatial.png";
        options.allowedExtensions = {"png"};
        const auto result = eui::platform::saveFileDialog(options);
        if (!result.selected()) {
            presenter().notice = result.error.empty() ? "已取消导出。" : result.error;
            return;
        }
        try {
            const auto rendered = viewport->render(960, 640);
            plot::writePng(result.paths.front(), rendered.width, rendered.height, rendered.rgba, 144);
            presenter().notice = "已导出当前相机视图：" + result.paths.front();
        } catch (const std::exception& error) {
            presenter().notice = error.what();
        }
    }

    void shutdown() {
        session.shutdownHandler()();
    }
};

} // namespace evolution
#else
namespace evolution {
struct SpatialPage : PlotPage {};
}
#endif
