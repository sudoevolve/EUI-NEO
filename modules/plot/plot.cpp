#include "modules/plot/plot.h"

#include "core/render/text.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>
#include <sstream>
#include <iomanip>

namespace modules::plot {
namespace {
bool transformAxes(Axes& axes, Point anchor, double factor, Point shift) {
    Axes next = axes;
    const auto change = [&](Axis& axis, double center, double delta) {
        auto a = axis.denormalize(center + (0 - center) * factor + delta);
        auto b = axis.denormalize(center + (1 - center) * factor + delta);
        if (!a || !b || *a == *b)
            return false;
        axis.setRange({std::min(*a, *b), std::max(*a, *b)});
        return true;
    };
    if (!change(next.x, anchor.x, shift.x) || !change(next.y, anchor.y, shift.y))
        return false;
    axes = next;
    return true;
}
Axes axesForSeries(const Axes& primary, const std::optional<Axis>& secondary, const Series& series) {
    Axes result = primary;
    if (series.yAxis == YAxis::Secondary && secondary)
        result.y = *secondary;
    return result;
}
void appendLine(Batch& batch, Point a, Point b, float width = 1) {
    const double length = std::hypot(b.x - a.x, b.y - a.y);
    if (length == 0)
        return;
    const double nx = -(b.y - a.y) / length * width / 2, ny = (b.x - a.x) / length * width / 2;
    const Vertex p[] = {{float(a.x + nx), float(a.y + ny)},
                        {float(b.x + nx), float(b.y + ny)},
                        {float(b.x - nx), float(b.y - ny)},
                        {float(a.x - nx), float(a.y - ny)}};
    for (int i : {0, 1, 2, 0, 2, 3})
        batch.vertices.push_back(p[i]);
}
void appendPolarCircle(Batch& batch, const PolarAxes& axes, double radius, Viewport viewport) {
    constexpr int segments = 96;
    constexpr double pi = 3.14159265358979323846;
    const double fullAngle = axes.angleUnit() == AngleUnit::Degrees ? 360 : 2 * pi;
    for (int i = 1; i <= segments; ++i) {
        const auto a = axes.toScreen({fullAngle * (i - 1) / segments, radius}, viewport);
        const auto b = axes.toScreen({fullAngle * i / segments, radius}, viewport);
        if (a && b)
            appendLine(batch, *a, *b);
    }
}

Batch backgroundBatch(double width, double height, const PlotStyle& style) {
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    return {{{0, 0}, {w, 0}, {w, h}, {0, 0}, {w, h}, {0, h}}, style.background};
}

struct FrameLabel {
    std::string id, text;
    float x, y, width;
};
struct LegendLabel {
    std::size_t series;
    float x, width;
};
struct CartesianFrame {
    float left, top, width, height, right;
    std::vector<FrameLabel> labels;
    std::vector<LegendLabel> legend;
    std::vector<ExportPath> grid;
};

CartesianFrame cartesianFrame(const Axes& axes, const std::optional<Axis>& secondary,
                               const std::vector<Series>& series, const std::string& title,
                               float width, float height, const PlotStyle& style) {
    const auto yticks = axes.y.ticks(std::clamp(int(height / 60), 2, 10));
    const auto secondaryTicks = secondary ? secondary->ticks(std::clamp(int(height / 60), 2, 10)) : std::vector<Tick>{};
    float labelWidth = 0, right = 18;
    for (const auto& tick : yticks) {
        if (tick.major) {
            labelWidth = std::max(labelWidth, core::TextPrimitive::measureTextWidth(tick.label, {}, 12));
        }
    }
    for (const auto& tick : secondaryTicks) {
        if (tick.major) {
            right = std::max(right, core::TextPrimitive::measureTextWidth(tick.label, {}, 12) + 16);
        }
    }
    const bool legend = std::any_of(series.begin(), series.end(), [](const auto& value) {
        return !value.name.empty();
    });
    const float left = std::min(width * .4f, std::max(50.f, labelWidth + 16));
    const float top = (title.empty() && axes.y.label.empty() ? 16.f : 40.f) + (legend ? 24.f : 0.f);
    const float bottom = axes.x.label.empty() ? 38.f : 58.f;
    right = std::min(width * .4f, right);
    CartesianFrame frame{left, top, width - left - right, height - top - bottom, right, {}, {}, {}};
    if (frame.width <= 0 || frame.height <= 0) {
        return frame;
    }
    const auto label = [&](std::string id, std::string text, float x, float y, float w) {
        frame.labels.push_back({std::move(id), std::move(text), x, y, w});
    };
    const auto axisName = [](const Axis& axis) {
        return axis.label + (axis.unit.empty() ? "" : " (" + axis.unit + ")");
    };
    const auto line = [&](Point from, Point to) {
        frame.grid.push_back({{from, to}, false, false, style.grid, 1});
    };
    float previousEnd = -1;
    const auto xticks = axes.x.ticks(std::clamp(int(frame.width / 90), 2, 10));
    for (std::size_t i = 0; i < xticks.size(); ++i) {
        const auto& tick = xticks[i];
        const auto p = axes.x.normalize(tick.value);
        if (!tick.major || !p) {
            continue;
        }
        const float x = left + float(*p) * frame.width;
        line({x, top}, {x, top + frame.height});
        const float w = core::TextPrimitive::measureTextWidth(tick.label, {}, 12);
        const float textX = std::clamp(x - w / 2, 0.f, std::max(0.f, width - w));
        if (textX >= previousEnd + 4) {
            label(".xtick." + std::to_string(i), tick.label, textX, top + frame.height + 5, w + 2);
            previousEnd = textX + w;
        }
    }
    for (std::size_t i = 0; i < yticks.size(); ++i) {
        const auto p = axes.y.normalize(yticks[i].value);
        if (yticks[i].major && p) {
            const float y = top + float(1 - *p) * frame.height;
            line({left, y}, {left + frame.width, y});
            label(".ytick." + std::to_string(i), yticks[i].label, 4, y - 7, left - 8);
        }
    }
    for (std::size_t i = 0; i < secondaryTicks.size(); ++i) {
        const auto p = secondary->normalize(secondaryTicks[i].value);
        if (secondaryTicks[i].major && p) {
            label(".ytick.secondary." + std::to_string(i), secondaryTicks[i].label,
                  left + frame.width + 5, top + float(1 - *p) * frame.height - 7, right - 5);
        }
    }
    label(".title", title, left, 2, frame.width);
    label(".xlabel", axisName(axes.x), left, top + frame.height + 27, frame.width);
    label(".ylabel", axisName(axes.y), 0, 20, width);
    if (secondary) {
        label(".ylabel.secondary", axisName(*secondary), left + frame.width, 20, right);
    }
    float legendTotal = 0;
    for (std::size_t i = 0; i < series.size(); ++i) {
        if (!series[i].name.empty()) {
            const float w = std::min(frame.width, core::TextPrimitive::measureTextWidth(series[i].name, {}, 12) + 24);
            frame.legend.push_back({i, 0, w});
            legendTotal += w;
        }
    }
    if (!frame.legend.empty()) {
        legendTotal += float(frame.legend.size() - 1) * 8;
    }
    float legendX = left + std::max(0.f, (frame.width - legendTotal) / 2);
    for (auto& item : frame.legend) {
        item.x = legendX;
        legendX += item.width + 8;
    }
    frame.legend.erase(std::remove_if(frame.legend.begin(), frame.legend.end(), [&](const auto& item) {
        return item.x + item.width > width - 8;
    }), frame.legend.end());
    return frame;
}
} // namespace

struct Plot::State {
    explicit State(Budget budget) : renderer(budget) {}
    Axes axes;
    std::optional<Axis> secondaryY;
    std::vector<Series> series;
    Renderer renderer;
    PlotStyle style;
    std::vector<PointIndex> indexes;
    bool dirty = true, enabled = true, dragging = false, boxZoom = false, measuring = false;
    Axes dragAxes;
    Point pointer, press;
    Viewport viewport;
    double dpi = 0, pointerScale = 1;
    std::string title;
    std::optional<Probe> probe;
    std::optional<Point> cursor;
    std::optional<Probe> selected;
    std::optional<Point> measureStart;
    std::optional<Measurement> measurement;
    std::vector<Path> paths;
    std::vector<Annotation> annotations;
    void invalidate() { dirty = true; }
    static Axes fittedAxes(Axes axes, const std::vector<Series>& series) {
        std::vector<Data> visible;
        for (const auto& value : series)
            if (value.visible) {
                visible.push_back(value.data);
                // 自动范围需要包括柱宽、基线和误差包络，而不只是中心采样点。
                std::vector<double> x, y;
                const bool extra = value.graph == Graph::Bar || value.graph == Graph::Area ||
                                   value.graph == Graph::Stem || value.graph == Graph::ErrorBars ||
                                   value.graph == Graph::Band;
                for (std::size_t i = 0; extra && i < value.data.size(); ++i) {
                    const auto p = value.data.at(i);
                    if (!std::isfinite(p.x) || !std::isfinite(p.y))
                        continue;
                    if (value.graph == Graph::Bar) {
                        x.push_back(p.x - value.style.barWidth / 2);
                        y.push_back(p.y);
                        x.push_back(p.x + value.style.barWidth / 2);
                        y.push_back(p.y);
                    }
                    if (value.graph == Graph::Bar || value.graph == Graph::Area ||
                        value.graph == Graph::Stem) {
                        x.push_back(p.x);
                        y.push_back(value.baselines.empty() ? value.style.baseline : value.baselines.at(i));
                    }
                    if (value.graph == Graph::ErrorBars || value.graph == Graph::Band) {
                        if (value.lower.size() != value.data.size() ||
                            value.upper.size() != value.data.size())
                            throw std::invalid_argument("plot: invalid interval lengths");
                        x.push_back(p.x);
                        y.push_back(value.graph == Graph::Band ? value.lower[i] : p.y - value.lower[i]);
                        x.push_back(p.x);
                        y.push_back(value.graph == Graph::Band ? value.upper[i] : p.y + value.upper[i]);
                    }
                }
                if (!x.empty())
                    visible.emplace_back(x, y);
            }
        axes.fit(visible);
        return axes;
    }
    static Axes fitted(Axes axes, std::optional<Axis>& secondaryY, const std::vector<Series>& series) {
        axes = fittedAxes(axes, series);
        if (!secondaryY)
            return axes;
        auto primarySeries = series;
        auto secondarySeries = series;
        for (auto& value : primarySeries)
            if (value.yAxis == YAxis::Secondary)
                value.visible = false;
        for (auto& value : secondarySeries)
            if (value.yAxis == YAxis::Primary)
                value.visible = false;
        axes.y = fittedAxes(axes, primarySeries).y;
        Axes secondaryAxes;
        secondaryAxes.y = *secondaryY;
        *secondaryY = fittedAxes(secondaryAxes, secondarySeries).y;
        return axes;
    }
    void fit() { axes = fitted(axes, secondaryY, series); }
    void updateProbe(Point local) {
        probe.reset();
        for (std::size_t i = 0; i < indexes.size(); ++i) {
            const auto hit = indexes[i].nearest(local);
            if (hit && (!probe || hit->distance < probe->point.distance))
                probe = Probe{i, *hit};
        }
        cursor = probe ? std::optional<Point>{probe->point.data} : std::nullopt;
    }
};
Plot::Plot(Budget budget) : state_(std::make_shared<State>(budget)) {}
Plot::~Plot() = default;
void Plot::setSeries(std::vector<Series> series) {
    auto secondaryY = state_->secondaryY;
    const auto axes = State::fitted(state_->axes, secondaryY, series);
    state_->series = std::move(series);
    state_->axes = axes;
    state_->secondaryY = std::move(secondaryY);
    state_->probe.reset();
    state_->selected.reset();
    state_->invalidate();
}
const std::vector<Series>& Plot::series() const { return state_->series; }
void Plot::setAxes(Axes axes) {
    auto secondaryY = state_->secondaryY;
    state_->axes = State::fitted(std::move(axes), secondaryY, state_->series);
    state_->secondaryY = std::move(secondaryY);
    state_->invalidate();
}
const Axes& Plot::axes() const { return state_->axes; }
void Plot::setSecondaryYAxis(std::optional<Axis> axis) {
    state_->axes = State::fitted(state_->axes, axis, state_->series);
    state_->secondaryY = std::move(axis);
    state_->invalidate();
}
const std::optional<Axis>& Plot::secondaryYAxis() const { return state_->secondaryY; }

ExportScene Plot::exportScene(double width, double height) const {
    if (!std::isfinite(width) || !std::isfinite(height) || width < 160 || height < 120 ||
        width > 32768 || height > 32768) {
        throw std::invalid_argument("plot: invalid export dimensions");
    }
    const auto& state = *state_;
    const auto frame = cartesianFrame(state.axes, state.secondaryY, state.series, state.title,
                                      static_cast<float>(width), static_cast<float>(height), state.style);
    if (frame.width <= 0 || frame.height <= 0) {
        throw std::invalid_argument("plot: export dimensions leave no plot area");
    }
    ExportScene out;
    out.width = width;
    out.height = height;
    out.background = state.style.background;
    out.paths = frame.grid;
    const Viewport viewport{0, 0, frame.width, frame.height};
    // 使用绘制路径的同一份三角几何，保留阶梯、虚线、标记、区间和缺失值的语义。
    const auto triangles = [&](const std::vector<Vertex>& vertices, const std::array<float, 4>& color) {
        ExportPath path;
        path.closed = true;
        path.filled = true;
        path.lineWidth = 0;
        path.color = color;
        for (std::size_t i = 0; i + 2 < vertices.size(); i += 3) {
            std::vector<Point> points;
            for (std::size_t j = i; j < i + 3; ++j) {
                points.push_back({vertices[j].x + frame.left, vertices[j].y + frame.top});
            }
            // 统一绕向，非零填充规则下相邻三角形属于同一个连续填充。
            const double cross = (points[1].x - points[0].x) * (points[2].y - points[0].y) -
                                 (points[1].y - points[0].y) * (points[2].x - points[0].x);
            if (cross < 0) {
                std::swap(points[1], points[2]);
            }
            path.subpaths.push_back(std::move(points));
        }
        if (!path.subpaths.empty()) {
            path.points = std::move(path.subpaths.front());
            path.subpaths.erase(path.subpaths.begin());
            out.paths.push_back(std::move(path));
        }
    };
    for (const auto& series : state.series) {
        if (!series.visible) {
            continue;
        }
        const auto axes = axesForSeries(state.axes, state.secondaryY, series);
        triangles(tessellate(series, axes, viewport), series.style.color);
        triangles(missingGeometry(series, axes, viewport), series.style.missingColor);
    }
    for (const auto& path : state.paths) {
        triangles(pathGeometry(path.points, path.style, path.closed, path.filled, state.axes, viewport), path.style.color);
    }
    out.paths.push_back({{{frame.left, frame.top}, {frame.left + frame.width, frame.top},
                         {frame.left + frame.width, frame.top + frame.height}, {frame.left, frame.top + frame.height}},
                        true, false, state.style.axes, 1});
    for (const auto& label : frame.labels) {
        if (!label.text.empty()) {
            out.texts.push_back({{label.x, label.y + 12}, label.text, 12, state.style.text,
                                 core::TextPrimitive::measureTextWidth(label.text, {}, 12)});
        }
    }
    for (const auto& item : frame.legend) {
        const auto& series = state.series[item.series];
        auto color = series.style.color;
        color[3] = series.visible ? .3f : .08f;
        out.paths.push_back({{{item.x, frame.top - 22}, {item.x + item.width, frame.top - 22},
                             {item.x + item.width, frame.top - 2}, {item.x, frame.top - 2}}, true, true, color, 0});
        const auto textWidth = core::TextPrimitive::measureTextWidth(series.name, {}, 12);
        out.texts.push_back({{item.x + (item.width - textWidth) / 2, frame.top - 7}, series.name, 12, state.style.text, textWidth});
    }
    for (const auto& annotation : state.annotations) {
        const auto p = state.axes.toScreen(annotation.position, viewport);
        if (p && p->x >= 0 && p->y >= 0 && p->x <= frame.width && p->y <= frame.height) {
            out.texts.push_back({{p->x + frame.left, p->y + frame.top + 12}, annotation.text, 12, state.style.text});
        }
    }
    return out;
}
void Plot::setVisible(std::size_t series, bool visible) {
    state_->series.at(series).visible = visible;
    state_->probe.reset();
    state_->fit();
    state_->invalidate();
    if (state_->selected && state_->selected->series == series)
        state_->selected.reset();
}
void Plot::setEnabled(bool enabled) {
    state_->enabled = enabled;
    if (!enabled) {
        state_->dragging = false;
        state_->probe.reset();
    }
}
void Plot::setTitle(std::string title) { state_->title = std::move(title); }
void Plot::setStyle(PlotStyle style) {
    style.validate();
    if (!(state_->style == style)) {
        state_->style = std::move(style);
        state_->dirty = true;
    }
}
const PlotStyle& Plot::style() const { return state_->style; }
void Plot::setPaths(std::vector<Path> paths) {
    state_->paths = std::move(paths);
    state_->invalidate();
}
void Plot::setAnnotations(std::vector<Annotation> annotations) {
    state_->annotations = std::move(annotations);
}
std::optional<Probe> Plot::selection() const { return state_->selected; }
std::optional<Measurement> Plot::measurement() const { return state_->measurement; }
void Plot::resetView() {
    state_->axes.x.resetAuto();
    state_->axes.y.resetAuto();
    if (state_->secondaryY)
        state_->secondaryY->resetAuto();
    state_->fit();
    state_->invalidate();
}
void Plot::pan(double horizontal, double vertical) {
    if (transformAxes(state_->axes, {}, 1, {horizontal, vertical}))
        state_->invalidate();
}
void Plot::zoom(Point anchor, double factor) {
    if (std::isfinite(factor) && factor > 0 && transformAxes(state_->axes, anchor, factor, {}))
        state_->invalidate();
}
std::optional<Probe> Plot::probe() const { return state_->probe; }
void Plot::setCursor(std::optional<Point> cursor) {
    if (cursor && (!std::isfinite(cursor->x) || !std::isfinite(cursor->y)))
        throw std::invalid_argument("plot: cursor must be finite");
    state_->cursor = cursor;
}
std::optional<Point> Plot::cursor() const { return state_->cursor; }
void Plot::releaseGpu() {
    state_->renderer.release();
    state_->indexes.clear();
    state_->dirty = true;
}

void Plot::compose(eui::Ui& ui, const std::string& id, float width, float height, double dpi) {
    if (!std::isfinite(width) || !std::isfinite(height) || width < 160 || height < 120 ||
        !std::isfinite(dpi) || dpi <= 0)
        throw std::invalid_argument("plot: viewport needs at least 160x120 logical pixels");
    auto& state = *state_;
    const auto frame = cartesianFrame(state.axes, state.secondaryY, state.series, state.title, width, height, state.style);
    const float left = frame.left, top = frame.top;
    const float plotWidth = frame.width, plotHeight = frame.height;
    if (plotWidth <= 0 || plotHeight <= 0) {
        return;
    }
    const Viewport viewport{0, 0, plotWidth, plotHeight};
    if (state.viewport.width != plotWidth || state.viewport.height != plotHeight || state.dpi != dpi)
        state.dirty = true;
    if (state.dirty) {
        state.viewport = viewport;
        state.dpi = dpi;
        std::vector<Batch> batches{backgroundBatch(plotWidth, plotHeight, state.style)};
        Batch grid{{}, state.style.grid};
        for (const auto& path : frame.grid) {
            appendLine(grid, {path.points[0].x - left, path.points[0].y - top},
                       {path.points[1].x - left, path.points[1].y - top});
        }
        batches.push_back(std::move(grid));
        state.indexes.resize(state.series.size());
        for (std::size_t i = 0; i < state.series.size(); ++i) {
            const auto& series = state.series[i];
            if (series.visible) {
                const auto seriesAxes = axesForSeries(state.axes, state.secondaryY, series);
                batches.push_back({tessellate(series, seriesAxes, viewport), series.style.color});
                // Missing samples remain gaps; draw a small marker at the baseline in the configured
                // missing-value color so an invalid sample is visible without inventing a Y value.
                batches.push_back({missingGeometry(series, seriesAxes, viewport), series.style.missingColor});
                state.indexes[i].rebuild(series.data, seriesAxes, viewport);
            } else
                state.indexes[i].clear();
        }
        for (const auto& path : state.paths) {
            batches.push_back(
                {pathGeometry(path.points, path.style, path.closed, path.filled, state.axes, viewport),
                 path.style.color});
        }
        const bool vulkanPreview = state.dragging && eui::image::gpuDevice().api == eui::GpuApi::Vulkan;
        const double renderScale = vulkanPreview ? 0.5 : 1.0;
        state.renderer.render(batches, plotWidth, plotHeight, dpi * renderScale);
        state.dirty = false;
    }
    const std::weak_ptr<State> weak = state_;
    ui.stack(id)
        .size(width, height)
        .clip()
        .content([&] {
            ui.rect(id + ".background")
                .size(width, height)
                .color({state.style.background[0], state.style.background[1], state.style.background[2], state.style.background[3]})
                .build();
            ui.image(id + ".data")
                .position(left, top)
                .size(plotWidth, plotHeight)
                .texture(state.renderer.image(), state.renderer.revision())
                .flipVertically()
                .build();
            ui.rect(id + ".axes")
                .position(left, top)
                .size(plotWidth, plotHeight)
                .color({0, 0, 0, 0})
                .border(1, {state.style.axes[0], state.style.axes[1], state.style.axes[2], state.style.axes[3]})
                .build();
            const auto label = [&](const std::string& key, const std::string& text, float x, float y, float w) {
                ui.text(id + key)
                    .position(x, y)
                    .size(w, 18)
                    .text(text)
                    .fontSize(12)
                    .color({state.style.text[0], state.style.text[1], state.style.text[2], state.style.text[3]})
                    .build();
            };
            for (const auto& item : frame.labels) {
                label(item.id, item.text, item.x, item.y, item.width);
            }
            for (const auto& item : frame.legend) {
                const auto i = item.series;
                const auto& series = state.series[i];
                const float legendX = item.x, w = item.width;
                ui.rect(id + ".legend." + std::to_string(i))
                    .position(legendX, top - 22)
                    .size(w, 20)
                    .color({series.style.color[0], series.style.color[1], series.style.color[2],
                            series.visible ? 0.3f : 0.08f})
                    .disabled(!state.enabled)
                    .onClick([weak, i] {
                        if (const auto s = weak.lock(); s && i < s->series.size()) {
                            s->series[i].visible = !s->series[i].visible;
                            s->probe.reset();
                            s->selected.reset();
                            s->fit();
                            s->invalidate();
                        }
                    })
                    .build();
                ui.text(id + ".legend.text." + std::to_string(i))
                    .position(legendX, top - 21)
                    .size(w, 20)
                    .text(series.name)
                    .fontSize(12)
                    .horizontalAlign(core::HorizontalAlign::Center)
                    .verticalAlign(core::VerticalAlign::Center)
                    .color({state.style.text[0], state.style.text[1], state.style.text[2], state.style.text[3]})
                    .build();
            }
            ui.rect(id + ".input")
                .position(left, top)
                .size(plotWidth, plotHeight)
                .color({0, 0, 0, 0})
                .disabled(!state.enabled)
                .acceptedButtons(core::PointerButton::Left | core::PointerButton::Right)
                .onPress([weak](const core::PointerEvent& event, const core::Rect& bounds) {
                    if (const auto s = weak.lock()) {
                        if (event.button == core::PointerButton::Right) {
                            s->axes.x.resetAuto();
                            s->axes.y.resetAuto();
                            s->fit();
                            s->invalidate();
                            return;
                        }
                        // Runtime 的 press/drag 使用物理坐标，move 使用逻辑坐标。
                        s->pointerScale = bounds.width / s->viewport.width;
                        s->press = {(event.x - bounds.x) / s->pointerScale,
                                    (event.y - bounds.y) / s->pointerScale};
                        s->pointer = s->press;
                        s->dragAxes = s->axes;
                        s->dragging = true;
                        s->boxZoom = event.modifiers.shift;
                        s->measuring = event.modifiers.control;
                    }
                })
                .onMove([weak](const core::PointerEvent& event, const core::Rect& bounds) {
                    if (const auto s = weak.lock()) {
                        s->pointer = {event.x - bounds.x, event.y - bounds.y};
                        if (!s->dragging && !s->dirty)
                            s->updateProbe(s->pointer);
                    }
                    return true;
                })
                .onDrag([weak](const core::dsl::DragEvent& event) {
                    if (const auto s = weak.lock(); s && s->dragging && s->enabled) {
                        s->pointer = {s->press.x + event.totalX / s->pointerScale,
                                      s->press.y + event.totalY / s->pointerScale};
                        if (s->boxZoom || s->measuring)
                            return;
                        auto next = s->dragAxes;
                        if (transformAxes(next, {}, 1,
                                          {-event.totalX / s->pointerScale / s->viewport.width,
                                           event.totalY / s->pointerScale / s->viewport.height})) {
                            s->axes = next;
                            s->invalidate();
                        }
                    }
                })
                .onRelease([weak](const core::PointerEvent& event, const core::Rect& bounds) {
                    if (const auto s = weak.lock(); s && s->dragging) {
                        const bool viewWasClean = !s->dirty;
                        s->dragging = false;
                        s->dirty = true;
                        if (event.action == core::PointerAction::Cancel)
                            return;
                        const Point end{
                            std::clamp((event.x - bounds.x) / s->pointerScale, 0.0, s->viewport.width),
                            std::clamp((event.y - bounds.y) / s->pointerScale, 0.0, s->viewport.height)};
                        const auto a = s->dragAxes.toData(s->press, s->viewport),
                                   b = s->dragAxes.toData(end, s->viewport);
                        if (s->boxZoom && a && b && std::abs(end.x - s->press.x) > 3 &&
                            std::abs(end.y - s->press.y) > 3) {
                            s->axes.x.setRange({std::min(a->x, b->x), std::max(a->x, b->x)});
                            s->axes.y.setRange({std::min(a->y, b->y), std::max(a->y, b->y)});
                            s->invalidate();
                        } else if (s->measuring && b) {
                            if (s->measureStart) {
                                s->measurement = Measurement{
                                    *s->measureStart, *b,
                                    std::hypot(b->x - s->measureStart->x, b->y - s->measureStart->y)};
                                s->measureStart.reset();
                            } else
                                s->measureStart = b;
                        } else if (std::hypot(end.x - s->press.x, end.y - s->press.y) <= 3 && viewWasClean) {
                            s->updateProbe(end);
                            s->selected = s->probe;
                        }
                    }
                })
                .onHover([weak](bool hovered) {
                    if (!hovered) {
                        if (const auto s = weak.lock()) {
                            s->probe.reset();
                            s->cursor.reset();
                        }
                    }
                })
                .onScroll([weak](const core::ScrollEvent& event) {
                    if (const auto s = weak.lock(); s && s->enabled) {
                        const Point anchor{s->pointer.x / s->viewport.width,
                                           1 - s->pointer.y / s->viewport.height};
                        if (transformAxes(s->axes, anchor, std::exp(std::clamp(-event.y * 0.12, -4.0, 4.0)),
                                          {}))
                            s->invalidate();
                    }
                })
                .build();
            const auto crosshair = state.probe ? std::optional<Point>{state.probe->point.data} : state.cursor;
            if (crosshair) {
                const auto p = state.axes.toScreen(*crosshair, viewport);
                if (p) {
                    ui.rect(id + ".cross.x")
                        .position(left + float(p->x), top)
                        .size(1, plotHeight)
                        .color({state.style.cursor[0], state.style.cursor[1], state.style.cursor[2], state.style.cursor[3]})
                        .build();
                    ui.rect(id + ".cross.y")
                        .position(left, top + float(p->y))
                        .size(plotWidth, 1)
                        .color({state.style.cursor[0], state.style.cursor[1], state.style.cursor[2], state.style.cursor[3]})
                        .build();
                }
            }
            if (state.dragging && state.boxZoom) {
                ui.rect(id + ".box")
                    .position(left + float(std::min(state.press.x, state.pointer.x)),
                              top + float(std::min(state.press.y, state.pointer.y)))
                    .size(float(std::abs(state.pointer.x - state.press.x)),
                          float(std::abs(state.pointer.y - state.press.y)))
                    .color({state.style.selection[0], state.style.selection[1], state.style.selection[2], state.style.selection[3]})
                    .build();
            }
            for (std::size_t i = 0; i < state.annotations.size(); ++i) {
                const auto& note = state.annotations[i];
                const auto p = state.axes.toScreen(note.position, viewport);
                if (p && p->x >= 0 && p->y >= 0 && p->x < plotWidth && p->y < plotHeight)
                    label(".annotation." + std::to_string(i), note.text, left + float(p->x),
                          top + float(p->y), plotWidth - float(p->x));
            }
        })
        .build();
}

struct PolarPlot::State {
    explicit State(Budget budget) : renderer(budget) {}
    PolarAxes axes;
    std::vector<Series> series;
    Renderer renderer;
    PlotStyle style;
    bool dirty = true;
    double diameter = 0;
    double dpi = 0;
    std::string title;
    void fit() {
        std::vector<Data> visible;
        for (const auto& value : series)
            if (value.visible)
                visible.push_back(value.data);
        axes.fit(visible);
    }
};
PolarPlot::PolarPlot(Budget budget) : state_(std::make_shared<State>(budget)) {}
PolarPlot::~PolarPlot() = default;
void PolarPlot::setSeries(std::vector<Series> series) {
    for (const auto& value : series)
        if (value.graph != Graph::Line && value.graph != Graph::Scatter)
            throw std::invalid_argument("plot: polar plot supports line and scatter only");
    state_->series = std::move(series);
    state_->fit();
    state_->dirty = true;
}
const std::vector<Series>& PolarPlot::series() const { return state_->series; }
void PolarPlot::setAxes(PolarAxes axes) {
    state_->axes = std::move(axes);
    state_->fit();
    state_->dirty = true;
}
const PolarAxes& PolarPlot::axes() const { return state_->axes; }
void PolarPlot::setTitle(std::string title) { state_->title = std::move(title); }
void PolarPlot::setStyle(PlotStyle style) {
    style.validate();
    if (!(state_->style == style)) {
        state_->style = std::move(style);
        state_->dirty = true;
    }
}
const PlotStyle& PolarPlot::style() const { return state_->style; }
void PolarPlot::releaseGpu() {
    state_->renderer.release();
    state_->dirty = true;
}
void PolarPlot::compose(eui::Ui& ui, const std::string& id, float width, float height, double dpi) {
    if (!std::isfinite(width) || !std::isfinite(height) || width < 160 || height < 160 ||
        !std::isfinite(dpi) || dpi <= 0)
        throw std::invalid_argument("plot: polar viewport needs at least 160x160 logical pixels");
    auto& state = *state_;
    const float top = state.title.empty() ? 10.f : 30.f;
    const float diameter = std::min(width - 20.f, height - top - 10.f);
    const float left = (width - diameter) / 2.f;
    const Viewport viewport{0, 0, diameter, diameter};
    if (state.dirty || state.diameter != diameter || state.dpi != dpi) {
        Batch grid{{}, state.style.grid};
        for (const auto& tick : state.axes.radius.ticks(std::clamp(int(diameter / 60), 2, 10)))
            if (tick.major && tick.value > 0)
                appendPolarCircle(grid, state.axes, tick.value, viewport);
        constexpr double pi = 3.14159265358979323846;
        const double fullAngle = state.axes.angleUnit() == AngleUnit::Degrees ? 360 : 2 * pi;
        for (int i = 0; i < 8; ++i) {
            const auto edge =
                state.axes.toScreen({fullAngle * i / 8, state.axes.radius.range().max}, viewport);
            if (edge)
                appendLine(grid, {diameter / 2, diameter / 2}, *edge);
        }
        std::vector<Batch> batches{backgroundBatch(diameter, diameter, state.style)};
        batches.push_back(std::move(grid));
        for (const auto& series : state.series)
            if (series.visible)
                batches.push_back({polarTessellate(series, state.axes, viewport), series.style.color});
        state.renderer.render(batches, diameter, diameter, dpi);
        state.diameter = diameter;
        state.dpi = dpi;
        state.dirty = false;
    }
    ui.stack(id)
        .size(width, height)
        .clip()
        .content([&] {
            ui.rect(id + ".background")
                .size(width, height)
                .color({state.style.background[0], state.style.background[1], state.style.background[2], state.style.background[3]})
                .build();
            ui.image(id + ".data")
                .position(left, top)
                .size(diameter, diameter)
                .texture(state.renderer.image(), state.renderer.revision())
                .flipVertically()
                .build();
            if (!state.title.empty())
                ui.text(id + ".title")
                    .position(left, 2.f)
                    .size(diameter, 18.f)
                    .text(state.title)
                    .fontSize(12)
                    .color({state.style.text[0], state.style.text[1], state.style.text[2], state.style.text[3]})
                    .build();
        })
        .build();
}

struct HeatmapPlot::State {
    explicit State(Budget budget) : renderer(budget) {}
    std::optional<ScalarField> field;
    ColorScale scale;
    Axes axes, dragAxes;
    Renderer renderer;
    PlotStyle style;
    bool dirty = true, enabled = true, dragging = false, boxZoom = false;
    double width = 0, height = 0, dpi = 0, pointerScale = 1;
    Point pointer, press;
    std::optional<FieldPick> probe;
    std::string title;
    void fit() {
        if (!field) {
            axes.x.fit({});
            axes.y.fit({});
            return;
        }
        const auto extent = [](Range range, Scale mode) -> std::optional<Range> {
            if (mode == Scale::Linear || range.min > 0)
                return range;
            if (range.max <= 0)
                return std::nullopt;
            return Range{std::max(std::numeric_limits<double>::min(), range.max * 1e-6), range.max};
        };
        axes.x.fit(extent(field->xRange(), axes.x.scale()));
        axes.y.fit(extent(field->yRange(), axes.y.scale()));
    }
    void reset() {
        axes.x.resetAuto();
        axes.y.resetAuto();
        fit();
        dirty = true;
        probe.reset();
    }
};
HeatmapPlot::HeatmapPlot(Budget budget) : state_(std::make_shared<State>(budget)) {}
HeatmapPlot::~HeatmapPlot() = default;
void HeatmapPlot::setField(ScalarField field) {
    state_->field = std::move(field);
    state_->scale.fit(*state_->field);
    state_->fit();
    state_->probe.reset();
    state_->dirty = true;
}
const std::optional<ScalarField>& HeatmapPlot::field() const noexcept { return state_->field; }
void HeatmapPlot::setColorScale(ColorScale scale) {
    if (state_->field)
        scale.fit(*state_->field);
    state_->scale = std::move(scale);
    state_->dirty = true;
}
const ColorScale& HeatmapPlot::colorScale() const noexcept { return state_->scale; }
void HeatmapPlot::setAxes(Axes axes) {
    state_->axes = std::move(axes);
    state_->fit();
    state_->dirty = true;
    state_->probe.reset();
}
const Axes& HeatmapPlot::axes() const noexcept { return state_->axes; }
void HeatmapPlot::resetView() { state_->reset(); }
void HeatmapPlot::pan(double x, double y) {
    if (transformAxes(state_->axes, {}, 1, {x, y})) {
        state_->dirty = true;
        state_->probe.reset();
    }
}
void HeatmapPlot::zoom(Point anchor, double factor) {
    if (!std::isfinite(factor) || factor <= 0)
        return;
    if (transformAxes(state_->axes, anchor, factor, {})) {
        state_->dirty = true;
        state_->probe.reset();
    }
}
void HeatmapPlot::setEnabled(bool enabled) {
    state_->enabled = enabled;
    if (!enabled) {
        state_->dragging = false;
        state_->probe.reset();
    }
}
std::optional<FieldPick> HeatmapPlot::probe() const { return state_->probe; }
void HeatmapPlot::setTitle(std::string title) { state_->title = std::move(title); }
void HeatmapPlot::setStyle(PlotStyle style) {
    style.validate();
    if (!(state_->style == style)) {
        state_->style = std::move(style);
        state_->dirty = true;
    }
}
const PlotStyle& HeatmapPlot::style() const { return state_->style; }
void HeatmapPlot::releaseGpu() {
    state_->renderer.release();
    state_->dirty = true;
}
void HeatmapPlot::compose(eui::Ui& ui, const std::string& id, float width, float height, double dpi) {
    if (!std::isfinite(width) || !std::isfinite(height) || width < 160 || height < 120 ||
        !std::isfinite(dpi) || dpi <= 0)
        throw std::invalid_argument("plot: heatmap viewport needs at least 160x120 logical pixels");
    auto& s = *state_;
    const auto yticks = s.axes.y.ticks(std::clamp(int(height / 60), 2, 10));
    float labelWidth = 0;
    for (const auto& tick : yticks)
        if (tick.major)
            labelWidth = std::max(labelWidth, core::TextPrimitive::measureTextWidth(tick.label, {}, 12));
    const float left = std::min(width * .3f, std::max(50.f, labelWidth + 12));
    const float top = s.title.empty() ? 16.f : 38.f, bottom = s.axes.x.label.empty() ? 36.f : 58.f;
    const float barWidth = 14, gap = 10, right = 76;
    const float imageWidth = width - left - right, contentHeight = height - top - bottom;
    if (imageWidth <= 0 || contentHeight <= 0)
        return;
    const Viewport viewport{0, 0, imageWidth, contentHeight};
    const auto xticks = s.axes.x.ticks(std::clamp(int(imageWidth / 90), 2, 10));
    if (s.dirty || s.width != imageWidth || s.height != contentHeight || s.dpi != dpi) {
        std::vector<Batch> batches{backgroundBatch(imageWidth + gap + barWidth, contentHeight, s.style)};
        if (s.field)
            for (auto& tile : heatmapTiles(*s.field, s.scale, s.axes, viewport))
                batches.push_back({std::move(tile.vertices), tile.color});
        for (auto tile : colorbarTiles(s.scale, {0, 0, barWidth, contentHeight})) {
            for (auto& v : tile.vertices)
                v.x += imageWidth + gap;
            batches.push_back({std::move(tile.vertices), tile.color});
        }
        s.renderer.render(batches, imageWidth + gap + barWidth, contentHeight, dpi);
        s.width = imageWidth;
        s.height = contentHeight;
        s.dpi = dpi;
        s.dirty = false;
    }
    const std::weak_ptr<State> weak = state_;
    ui.stack(id)
        .size(width, height)
        .clip()
        .content([&] {
            ui.rect(id + ".background")
                .size(width, height)
                .color({s.style.background[0], s.style.background[1], s.style.background[2], s.style.background[3]})
                .build();
            ui.image(id + ".data")
                .position(left, top)
                .size(imageWidth + gap + barWidth, contentHeight)
                .texture(s.renderer.image(), s.renderer.revision())
                .flipVertically()
                .build();
            const auto label = [&](const std::string& key, const std::string& text, float x, float y,
                                   float w) {
                ui.text(id + key)
                    .position(x, y)
                    .size(w, 18)
                    .text(text)
                    .fontSize(12)
                    .color({s.style.text[0], s.style.text[1], s.style.text[2], s.style.text[3]})
                    .build();
            };
            label(".title", s.title, left, 2, imageWidth);
            label(".xlabel", s.axes.x.label + (s.axes.x.unit.empty() ? "" : " (" + s.axes.x.unit + ")"), left,
                  top + contentHeight + 25, imageWidth);
            float previousEnd = -1;
            for (std::size_t i = 0; i < xticks.size(); ++i)
                if (xticks[i].major) {
                    const auto t = s.axes.x.normalize(xticks[i].value);
                    const float w = core::TextPrimitive::measureTextWidth(xticks[i].label, {}, 12) + 2;
                    if (t) {
                        const float x =
                            std::clamp(left + float(*t) * imageWidth - w / 2, 0.f, std::max(0.f, width - w));
                        if (x > previousEnd + 4) {
                            label(".xtick." + std::to_string(i), xticks[i].label, x, top + contentHeight + 5,
                                  w);
                            previousEnd = x + w;
                        }
                    }
                }
            for (std::size_t i = 0; i < yticks.size(); ++i)
                if (yticks[i].major) {
                    const auto t = s.axes.y.normalize(yticks[i].value);
                    if (t)
                        label(".ytick." + std::to_string(i), yticks[i].label, 4,
                              top + float(1 - *t) * contentHeight - 7, left - 8);
                }
            const auto range = s.scale.range();
            for (int i = 0; i < 3; ++i) {
                const double f = i / 2.;
                const double v = s.scale.mode() == ColorScaleMode::Log10
                                     ? std::exp(std::log(range.min) * (1 - f) + std::log(range.max) * f)
                                     : range.min * (1 - f) + range.max * f;
                std::ostringstream text;
                text << std::setprecision(4) << v;
                label(".colorbar." + std::to_string(i), text.str(), left + imageWidth + gap + barWidth + 4,
                      top + contentHeight * float(1 - f) - 8, 48);
            }
            ui.rect(id + ".input")
                .position(left, top)
                .size(imageWidth, contentHeight)
                .color({0, 0, 0, 0})
                .disabled(!s.enabled)
                .acceptedButtons(core::PointerButton::Left | core::PointerButton::Right)
                .onPress([weak](const core::PointerEvent& e, const core::Rect& bounds) {
                    if (auto s = weak.lock(); s && s->enabled) {
                        if (e.button == core::PointerButton::Right) {
                            s->reset();
                            return;
                        }
                        s->pointerScale = bounds.width / s->width;
                        s->press = {(e.x - bounds.x) / s->pointerScale, (e.y - bounds.y) / s->pointerScale};
                        s->pointer = s->press;
                        s->dragAxes = s->axes;
                        s->dragging = true;
                        s->boxZoom = e.modifiers.shift;
                    }
                })
                .onMove([weak](const core::PointerEvent& e, const core::Rect& bounds) {
                    if (auto s = weak.lock(); s && s->enabled) {
                        s->pointer = {e.x - bounds.x, e.y - bounds.y};
                        const auto p = s->axes.toData(s->pointer, {0, 0, s->width, s->height});
                        s->probe = p && s->field ? pickField(*s->field, *p) : std::nullopt;
                    }
                    return true;
                })
                .onDrag([weak](const core::dsl::DragEvent& e) {
                    if (auto s = weak.lock(); s && s->enabled && s->dragging) {
                        s->pointer = {s->press.x + e.totalX / s->pointerScale,
                                      s->press.y + e.totalY / s->pointerScale};
                        if (s->boxZoom)
                            return;
                        auto next = s->dragAxes;
                        if (transformAxes(next, {}, 1,
                                          {-e.totalX / s->pointerScale / s->width,
                                           e.totalY / s->pointerScale / s->height})) {
                            s->axes = next;
                            s->dirty = true;
                            s->probe.reset();
                        }
                    }
                })
                .onRelease([weak](const core::PointerEvent& e, const core::Rect& bounds) {
                    if (auto s = weak.lock(); s && s->dragging) {
                        s->dragging = false;
                        if (e.action == core::PointerAction::Cancel || !s->boxZoom)
                            return;
                        Point end{std::clamp((e.x - bounds.x) / s->pointerScale, 0., s->width),
                                  std::clamp((e.y - bounds.y) / s->pointerScale, 0., s->height)};
                        const Viewport v{0, 0, s->width, s->height};
                        const auto a = s->dragAxes.toData(s->press, v), b = s->dragAxes.toData(end, v);
                        if (a && b && std::abs(end.x - s->press.x) > 3 && std::abs(end.y - s->press.y) > 3) {
                            s->axes.x.setRange({std::min(a->x, b->x), std::max(a->x, b->x)});
                            s->axes.y.setRange({std::min(a->y, b->y), std::max(a->y, b->y)});
                            s->dirty = true;
                            s->probe.reset();
                        }
                    }
                })
                .onHover([weak](bool hovered) {
                    if (auto s = weak.lock(); s && !hovered)
                        s->probe.reset();
                })
                .onScroll([weak](const core::ScrollEvent& e) {
                    if (auto s = weak.lock(); s && s->enabled)
                        if (transformAxes(s->axes, {s->pointer.x / s->width, 1 - s->pointer.y / s->height},
                                          std::exp(std::clamp(-e.y * .12, -4., 4.)), {})) {
                            s->dirty = true;
                            s->probe.reset();
                        }
                })
                .build();
            if (s.dragging && s.boxZoom)
                ui.rect(id + ".box")
                    .position(left + float(std::min(s.press.x, s.pointer.x)),
                              top + float(std::min(s.press.y, s.pointer.y)))
                    .size(float(std::abs(s.pointer.x - s.press.x)), float(std::abs(s.pointer.y - s.press.y)))
                    .color({s.style.selection[0], s.style.selection[1], s.style.selection[2], s.style.selection[3]})
                    .build();
        })
        .build();
}
} // namespace modules::plot
