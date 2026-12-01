#include "modules/plot/plot.h"
#include "modules/plot/plot3d.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>

namespace {
void require(bool value, const char* message) {
    if (!value) {
        throw std::runtime_error(message);
    }
}
std::string read(const char* filename) {
    std::ifstream file(filename, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}
}

int main() {
    using namespace modules::plot;
    try {
        Plot plot;
        Series series;
        series.name = "Measured";
        series.data = Data({0, 1, 2}, {-1, 1, 0});
        series.style.color = {.1f, .4f, .7f, 1};
        plot.setSeries({series});
        plot.setTitle("Export with axes");
        auto axes = plot.axes();
        axes.x.label = "Time";
        axes.x.unit = "s";
        axes.y.label = "Amplitude";
        axes.x.setRange({0, 2});
        axes.y.setRange({-1, 1});
        axes.x.formatter = [](double value) {
            return "T" + std::to_string(static_cast<int>(value * 10));
        };
        plot.setAxes(axes);
        plot.setAnnotations({{{1, 0}, "Annotation"}});
        const auto originalX = plot.axes().x.range();
        for (auto colors : {PlotStyle::dark(), PlotStyle::light()}) {
            plot.setStyle(colors);
            auto scene = plot.exportScene(640, 400);
            require(scene.background == colors.background, "export ignored current plot background");
            const auto hasText = [&](const std::string& text) {
                return std::any_of(scene.texts.begin(), scene.texts.end(), [&](const auto& item) {
                    return item.text == text && item.color == colors.text;
                });
            };
            require(hasText("Export with axes") && hasText("Time (s)") && hasText("Amplitude") &&
                    hasText("Measured") && hasText("T0") && hasText("T20") && hasText("Annotation"),
                    "export omitted title, units, legend, ticks or annotations");
            require(std::any_of(scene.paths.begin(), scene.paths.end(), [&](const auto& path) {
                return path.closed && !path.filled && path.color == colors.axes;
            }), "export omitted axes border");
            const auto paths = scene.paths.size();
            require(std::any_of(scene.paths.begin(), scene.paths.end(), [](const auto& path) {
                return path.filled && path.lineWidth == 0 && !path.subpaths.empty();
            }), "series triangles were not combined into one fill");
            writePdf(scene, "plot_presentation.pdf");
            writeSvg(scene, "plot_presentation.svg");
            const auto pdf = read("plot_presentation.pdf");
            require(pdf.find("Time \\(s\\)") != std::string::npos && pdf.find("Amplitude") != std::string::npos &&
                    pdf.find("T20") != std::string::npos && pdf.find("f\nQ\n") != std::string::npos,
                    "PDF lost axes text or fill-only vector geometry");
            require(read("plot_presentation.svg").find("Time (s)") != std::string::npos,
                    "SVG lost axes text");
            plot.setVisible(0, false);
            require(plot.exportScene(640, 400).paths.size() < paths, "hidden series was exported");
            plot.setVisible(0, true);
            require(plot.axes().x.range().min == originalX.min && plot.axes().x.range().max == originalX.max,
                    "style changed manual axes");
        }
        auto invalid = PlotStyle::light();
        invalid.text[0] = 2;
        bool rejected = false;
        try {
            plot.setStyle(invalid);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        require(rejected && plot.style() == PlotStyle::light(), "invalid style changed the working presentation");
        Plot3D spatial;
        const auto camera = spatial.view().camera;
        spatial.setStyle(PlotStyle::light());
        const auto image = spatial.render(48, 32);
        require(image.rgba[0] > 240 && image.rgba[1] > 240 && image.rgba[2] > 240,
                "3D light background was not applied");
        require(spatial.view().camera.distance == camera.distance && spatial.view().camera.yaw == camera.yaw,
                "3D style reset camera");
        const auto exported = spatial.exportScene(48, 32);
        require(!exported.texts.empty() && exported.texts.front().color == PlotStyle::light().text,
                "3D export labels ignored theme");
        std::remove("plot_presentation.pdf");
        std::remove("plot_presentation.svg");
        std::cout << "plot_presentation: themes, axes, units, legend and export passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
