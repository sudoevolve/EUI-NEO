#pragma once

#include "modules/plot/field.h"
#include "modules/plot/renderer.h"
#include "modules/plot/plot_style.h"
#include "modules/plot/export.h"
#include "eui/dsl.h"

namespace modules::plot {

/** @brief 一个原始数据探针命中，series 为当前序列下标。 */
struct Probe {
    /** @brief 序列在当前绘图区中的索引。 */
    std::size_t series = 0;
    /** @brief 数据点颜色。 */
    Pick point;
};

/** @brief 数据空间路径或多边形，不做曲线拟合。 */
struct Path {
    /** @brief 保持声明顺序的路径点列。 */
    std::vector<Point> points;
    /** @brief 图形或路径的外观参数。 */
    Style style;
    /** @brief 是否把路径末点连接回起点。 */
    bool closed = false;
    /** @brief 是否填充闭合路径内部。 */
    bool filled = false;
};
/** @brief 数据位置处的普通 UI 文本标注。 */
struct Annotation {
    /** @brief 数据或世界位置；导出场景使用目标图面坐标。 */
    Point position;
    /** @brief UTF-8 显示文本。 */
    std::string text;
};
/** @brief 两次 Ctrl 点击得到的数据坐标测距。 */
struct Measurement {
    /** @brief 测距或线段起点。 */
    Point from;
    /** @brief 测距或线段终点。 */
    Point to;
    /** @brief 距离，单位遵循所在坐标空间。 */
    double distance = 0;
};

/**
 * @brief 科学二维绘图区：普通 UI 排版坐标与标签，离屏纹理批量绘制数据。
 *
 * 所有修改和 compose 都在所属窗口 UI 线程调用；不复制控制器。Runtime 回调使用
 * weak_ptr，控制器销毁后不再访问状态。窗口关闭前必须调用 releaseGpu()。
 * 修改数据不播放插值动画；异步计算产生 Data 后由应用投递到 UI 线程 setSeries()。
 */
class Plot {
  public:
    /** @brief 二维科学绘图控制器；共享不可变数据快照，在所属 UI 线程修改和组合。 */
    explicit Plot(Budget budget = {});
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~Plot();
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Plot(const Plot&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Plot& operator=(const Plot&) = delete;
    /** @brief 替换序列列表，快照的原始块继续共享；自动轴重新拟合。 */
    void setSeries(std::vector<Series> series);
    /** @brief 返回当前序列的只读引用，有效至下一次修改。 */
    const std::vector<Series>& series() const;
    /** @brief 设置轴配置，自动轴重新拟合当前有效可见样本。 */
    void setAxes(Axes axes);
    /** @brief 借用当前坐标轴组合；修改对象后引用内容可能变化。 */
    const Axes& axes() const;
    /** @brief 设置可选次 Y 轴；次轴只拟合绑定 YAxis::Secondary 的可见序列。 */
    void setSecondaryYAxis(std::optional<Axis> axis);
    /** @brief 借用可选次 Y 轴；空值表示未启用。 */
    const std::optional<Axis>& secondaryYAxis() const;
    /** @brief 显隐序列，索引越界抛出 std::out_of_range。 */
    void setVisible(std::size_t series, bool visible);
    /** @brief 禁用时取消拖动与探针，保留绘图内容。 */
    void setEnabled(bool enabled);
    /** @brief 设置标题。 */
    void setTitle(std::string title);
    /** @brief 更新背景、坐标和交互配色；相同配色不触发数据重绘。 */
    void setStyle(PlotStyle style);
    /** @brief 借用当前绘图配色，后续 setStyle 会替换其内容。 */
    const PlotStyle& style() const;
    /** @brief 设置数据空间路径（支持折线、箭头和简单凸多边形）。 */
    void setPaths(std::vector<Path> paths);
    /** @brief 设置数据空间文本，绘图区外不显示。 */
    void setAnnotations(std::vector<Annotation> annotations);
    /** @brief 最新点击选择的原始点；替换数据或隐藏选中曲线时清空。 */
    std::optional<Probe> selection() const;
    /** @brief 获取最近完成的 Ctrl 点击测距。 */
    std::optional<Measurement> measurement() const;
    /** @brief 重置两轴为自动范围。 */
    void resetView();
    /** @brief 按单位轴坐标平移；不合法或溢出时保持原范围。 */
    void pan(double horizontal, double vertical);
    /** @brief 以单位轴坐标 anchor 为中心缩放，factor < 1 放大。 */
    void zoom(Point anchor, double factor);
    /** @brief 获取当前最近原始点；鼠标移出时为空。 */
    std::optional<Probe> probe() const;
    /** @brief 设置数据坐标十字光标；非有限坐标抛出 std::invalid_argument。 */
    void setCursor(std::optional<Point> cursor);
    /** @brief 获取当前十字光标数据坐标；由指针命中或外部链接更新。 */
    std::optional<Point> cursor() const;
    /** @brief 组合一个固定逻辑尺寸绘图区；dpi 为纹理分辨率倍率，必须为正有限数。 */
    void compose(eui::Ui& ui, const std::string& id, float width, float height, double dpi = 1);
    /** @brief 在当前轴范围下构建含网格、刻度、图例和数据的矢量导出场景；尺寸为逻辑像素，无需 GPU。 */
    ExportScene exportScene(double width, double height) const;
    /** @brief 在设备销毁前释放本对象持有的 GPU 资源，可重新 compose。 */
    void releaseGpu();

  private:
    struct State;
    std::shared_ptr<State> state_;
};

/** @brief 极坐标二维绘图区；数据 Point.x 为角度，Point.y 为非负半径。 */
class PolarPlot {
  public:
    /** @brief 极坐标科学绘图控制器；Point.x 为角度、Point.y 为非负半径。 */
    explicit PolarPlot(Budget budget = {});
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~PolarPlot();
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    PolarPlot(const PolarPlot&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    PolarPlot& operator=(const PolarPlot&) = delete;
    /** @brief 替换极坐标折线或散点序列，并重新拟合自动径向范围。 */
    void setSeries(std::vector<Series> series);
    /** @brief 借用当前绘制序列集合，修改后引用内容可能变化。 */
    const std::vector<Series>& series() const;
    /** @brief 设置角度和径向坐标轴配置，并保留自动径向拟合。 */
    void setAxes(PolarAxes axes);
    /** @brief 借用当前坐标轴组合；修改对象后引用内容可能变化。 */
    const PolarAxes& axes() const;
    /** @brief 设置窗口或组件标题文本。 */
    void setTitle(std::string title);
    /** @brief 更新背景、坐标和交互配色；相同配色不触发数据重绘。 */
    void setStyle(PlotStyle style);
    /** @brief 借用当前绘图配色，后续 setStyle 会替换其内容。 */
    const PlotStyle& style() const;
    /** @brief 组合圆形极坐标网格及数据；尺寸至少为 160x160 逻辑像素。 */
    void compose(eui::Ui& ui, const std::string& id, float width, float height, double dpi = 1);
    /** @brief 在所属窗口设备销毁前释放离屏 GPU 资源。 */
    void releaseGpu();

  private:
    struct State;
    std::shared_ptr<State> state_;
};

/** @brief 标量场热力图与颜色条；数据行列语义由 ScalarField 显式定义。 */
class HeatmapPlot {
  public:
    /** @brief 二维标量场热力图控制器，管理轴、色阶与拾取状态。 */
    explicit HeatmapPlot(Budget budget = {});
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~HeatmapPlot();
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    HeatmapPlot(const HeatmapPlot&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    HeatmapPlot& operator=(const HeatmapPlot&) = delete;
    /** @brief 设置不可变场快照，并将自动色阶拟合到场中有效样本。 */
    void setField(ScalarField field);
    /** @brief 借用当前热力图标量场；没有绑定时可能为空。 */
    const std::optional<ScalarField>& field() const noexcept;
    /** @brief 设置色图、范围和离散配置；自动范围会重新使用当前场。 */
    void setColorScale(ColorScale scale);
    /** @brief 借用当前热力图的标量色阶配置。 */
    const ColorScale& colorScale() const noexcept;
    /** Shared Axis semantics: automatic/manual, reversed and log ranges. */
    void setAxes(Axes axes);
    /** @brief 借用当前坐标轴组合；修改对象后引用内容可能变化。 */
    const Axes& axes() const noexcept;
    /** @brief 重置绘图区自动范围或相机视图。 */
    void resetView();
    /** @brief 按视图坐标平移；具体缩放由当前轴或相机范围决定。 */
    void pan(double horizontal, double vertical);
    /** @brief 按倍率改变视图范围或相机距离；倍率须为有效正数。 */
    void zoom(Point anchor, double factor);
    /** @brief 禁用交互时保留绘制内容，并取消当前拖动或探针。 */
    void setEnabled(bool enabled);
    /** @brief 取得当前数据探针；没有有效命中时为空。 */
    std::optional<FieldPick> probe() const;
    /** @brief 设置窗口或组件标题文本。 */
    void setTitle(std::string title);
    /** @brief 更新背景、坐标和交互配色；相同配色不触发数据重绘。 */
    void setStyle(PlotStyle style);
    /** @brief 借用当前绘图配色，后续 setStyle 会替换其内容。 */
    const PlotStyle& style() const;
    /** @brief 组合热力图、坐标轴和颜色条；支持拖拽、滚轮、Shift 框选及右键复位。 */
    void compose(eui::Ui& ui, const std::string& id, float width, float height, double dpi = 1);
    /** @brief 在所属窗口设备销毁前释放离屏 GPU 资源。 */
    void releaseGpu();

  private:
    struct State;
    std::shared_ptr<State> state_;
};

} // namespace modules::plot
