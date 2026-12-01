#include "components/linechart.h"
#include "components/input_model.h"
#include "core/runtime/runtime_hit_test.h"
#include "core/runtime/runtime_geometry.h"
#include <chrono>
#include <iostream>

std::size_t nodes(const core::dsl::Ui& ui) {
    std::size_t count = 0;
    const auto visit = [&](const auto& self, const core::dsl::Element& element) -> void {
        ++count; for (const auto& child : element.children) self(self, *child);
    };
    for (const auto& root : ui.roots()) visit(visit, *root);
    return count;
}

int main(int argc, char**) {
    using namespace components;
    const float nan = std::numeric_limits<float>::quiet_NaN();
    auto source = std::make_shared<std::vector<float>>(100000, .5f);
    (*source)[100] = 1; (*source)[101] = 0;
    auto points = linechart_detail::downsample(*source, 0, source->size(), 300, 200, 0, 1);
    if (points.size() > 1200 || points.front().x != 0 || points.back().x != 300) return 1;
    bool peak = false, valley = false;
    for (const auto& point : points) { peak |= point.y == 0; valley |= point.y == 200; }
    if (!peak || !valley) return 2;
    points = linechart_detail::downsample({0, .5f, nan, .5f, 1}, 0, 5, 100, 200, 0, 1);
    if (points.size() != 5 || std::isfinite(points[2].x)) return 3;
    if (!linechart_detail::downsample({}, 0, 20, 300, 200, 0, 1).empty()) return 4;
    if (!linechart_detail::downsample(*source, 200, 100, 300, 200, 0, 1).empty()) return 5;
    points = linechart_detail::downsample({-10, 0, 10}, 1, 3, 100, 200, -10, 10);
    if (points.size() != 2 || points.front().y != 100 || points.back().y != 0) return 6;
    core::dsl::Ui ui;
    std::uint64_t revision = 0;
    const auto build = [&](bool realtime) {
        ui.begin("chart");
        auto chart = lineChart(ui, "signal").size(356, 312);
        if (realtime) chart.data(source, ++revision);
        else chart.values(*source);
        chart.build(); ui.end(); ui.layout(356, 312);
    };
    build(true);
    if (nodes(ui) > 12 || ui.find("signal.line")->polygonPoints.size() > 1200) return 7;
    core::dsl::Element stroke;
    stroke.strokeWidth = 8; stroke.polygonPoints = {{0, 0}, {100, 0}, {nan, 0}, {200, 0}, {300, 0}};
    if (!core::dsl::polygonContains(stroke, 50, -3, 1, {0, 0, 300, 100}) ||
        core::dsl::polygonContains(stroke, 150, 0, 1, {0, 0, 300, 100})) return 8;
    const auto bounds = core::dsl::polygonVisualRect({0, 0, 300, 100}, 8);
    if (bounds.x != -6 || bounds.width != 312) return 9;
    ui.begin("legacy-range");
    lineChart(ui, "range")
        .size(400, 300)
        .values({-1, 0, 1})
        .range(-1, 1)
        .labels({"Negative", "Zero", "Positive"})
        .build();
    ui.end();
    ui.layout(400, 300);
    const auto pointY = [&](int index) {
        const auto* point = ui.find("range.point." + std::to_string(index));
        return point->frame.y + point->frame.height * .5f;
    };
    if (std::fabs(pointY(0) - 258) > .01f || std::fabs(pointY(1) - 164) > .01f ||
        std::fabs(pointY(2) - 70) > .01f) {
        std::cerr << "legacy lineChart ignored signed range\n";
        return 10;
    }
    std::vector<float> dense(120, .5f);
    std::vector<std::string> names;
    for (int i = 0; i < 120; ++i) {
        names.push_back("Sample " + std::to_string(i));
    }
    for (float width : {180.f, 500.f, 1000.f}) {
        ui.begin("dense-labels");
        lineChart(ui, "dense")
            .size(width, 300)
            .values(dense)
            .labels(names)
            .build();
        ui.end();
        ui.layout(width, 300);
        float previousRight = -1;
        int labelCount = 0;
        for (int i = 0; i < 120; ++i) {
            const auto* label = ui.find("dense.label." + std::to_string(i));
            if (!label) {
                continue;
            }
            if (label->frame.x < previousRight || label->frame.x + label->frame.width > width - 27) {
                std::cerr << "lineChart axis labels overlap or escape bounds\n";
                return 11;
            }
            previousRight = label->frame.x + label->frame.width;
            ++labelCount;
        }
        if (!ui.find("dense.label.0") || (width >= 500 && !ui.find("dense.label.119")) || labelCount >= 40) {
            return 12;
        }
    }
    // 仅显式传参时执行计时；常规 CTest 只验证行为与复杂度边界。
    if (argc > 1) {
        source->resize(5000);
        for (bool realtime : {false, true}) {
            for (int i = 0; i < 3; ++i) build(realtime);
            for (int i = 0; i < 10; ++i) {
                const auto start = std::chrono::steady_clock::now();
                build(realtime);
                const auto us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count();
                std::cout << "chart," << (realtime ? "realtime" : "legacy") << ",5000," << i << ',' << nodes(ui) << ',' << us << '\n';
            }
        }
        using Model = input_detail::InputModel;
        for (auto budget : {std::numeric_limits<std::size_t>::max(), std::size_t{8 * 1024 * 1024}}) {
            Model::InputState state; state.text.assign(1024 * 1024, 'a'); state.undoByteBudget = budget;
            for (int i = 0; i < 128; ++i) { state.text[0] = char('a' + i % 26); Model::pushUndoState(state); }
            std::cout << "undo," << budget << ',' << state.undoStack.size() << ',' << Model::historyBytes(state) << '\n';
        }
    }
    return 0;
}
