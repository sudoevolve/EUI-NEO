#pragma once

#include "eui/dsl.h"
#include "modules/plot/export.h"
#include "modules/plot/renderer.h"
#include "modules/plot/plot_style.h"
#include "modules/plot/scene3d.h"

namespace modules::plot {

/** @brief 两个世界点间的欧氏距离。 */
struct Measurement3D {
    Vec3 from /**< 测距或线段起点。 */, to /**< 测距或线段终点。 */;
    /** @brief 距离，单位遵循所在坐标空间。 */
    double distance = 0;
};
/** Interactive scientific viewport. Left drag orbits, Shift drag pans, wheel zooms,
 * right click resets, click selects, Ctrl clicks measure. UI thread only.
 * releaseGpu() must precede window destruction; retained UI references retire through core.
 */
class Plot3D {
  public:
    /** @brief 三维交互视图，管理相机、场景与测距；窗口退出前释放 GPU。 */
    explicit Plot3D(RenderSettings3D settings = {}, Budget gpuBudget = {});
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~Plot3D();
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Plot3D(const Plot3D &) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Plot3D &operator=(const Plot3D &) = delete;
    /** @brief 替换三维场景快照；在所属 UI 线程提交变更。 */
    void setScene(Scene3D scene);
    /** @brief 借用当前三维场景，不转移源数组所有权。 */
    const Scene3D &scene() const;
    /** @brief 恢复相机、色阶与标注等视图状态，不替换原始数据。 */
    void setView(ViewState3D view);
    /** @brief 借用三维视图状态；后续修改可能更新其内容。 */
    const ViewState3D &view() const;
    /** @brief 替换三维渲染预算、采样与背景配置。 */
    void setSettings(RenderSettings3D settings);
    /** @brief 更新三维背景、坐标轴和标签配色；保留相机与源数据。 */
    void setStyle(PlotStyle style);
    /** @brief 借用当前三维绘图配色。 */
    const PlotStyle& style() const;
    /** @brief 禁用交互时保留绘制内容，并取消当前拖动或探针。 */
    void setEnabled(bool enabled);
    /** @brief 重置绘图区自动范围或相机视图。 */
    void resetView();
    /** @brief 取得最近选择的原始样本或三维物体命中。 */
    std::optional<Pick3D> selection() const;
    /** @brief 取得最近完成的两点测距；尚未完成时为空。 */
    std::optional<Measurement3D> measurement() const;
    /** @brief 在所属窗口 UI 线程声明绘图区；width/height 为逻辑尺寸，dpi 为纹理倍率。 */
    void compose(eui::Ui &ui, const std::string &id, float width, float height, double dpi = 1);
    /** @brief 按相机与物理像素尺寸生成渲染结果；CPU 参考渲染不要求窗口上下文。 */
    Rendered3D render(std::uint32_t width, std::uint32_t height) const;
    /** Rerender at requested pixel size. 3D is an embedded raster layer, labels remain text. */
    ExportScene exportScene(std::uint32_t width, std::uint32_t height, double textScale = 1) const;
    /** @brief 在窗口设备销毁前释放绘图区持有的 GPU 资源。 */
    void releaseGpu();

  private:
    struct State;
    std::shared_ptr<State> state_;
};
} // namespace modules::plot
