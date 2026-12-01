#pragma once

#include "modules/plot/scene3d.h"
#include <functional>

namespace modules::plot {

/** Float64 grid points, x fastest: (z * ny + y) * nx + x. Positive spacing. */
struct VolumeLayout {
    /** @brief XYZ 三轴网格点数量。 */
    std::array<std::size_t, 3> dimensions{0, 0, 0};
    Vec3 spacing /**< XYZ 三轴正采样间距。 */{1, 1, 1}, origin /**< 体网格索引零点的世界坐标。 */;
    /** @brief 校验几何、相机或网格约束；非法值通过异常报告，不静默截断。 */
    void validate() const;
    /** @brief 计算三维体网格的样本总数。 */
    std::size_t sampleCount() const;
    /** @brief 计算体网格覆盖的世界坐标边界。 */
    Bounds3D bounds() const;
};
/** @brief 体数据块的起始体素索引与三轴样本数。 */
struct VolumeBrick {
    std::array<std::size_t, 3> first /**< 数据块第一体素的 XYZ 索引。 */{}, size /**< 数据块沿 XYZ 的样本数量。 */{};
};
/** UI-thread LRU cache. Loader fills one brick, including edge bricks, in x-fast order.
 * Shared dense storage is never cloned. Missing values are NaN/Inf. Revisions invalidate cached
 * bricks explicitly; asynchronous loaders must publish completed snapshots on the UI thread.
 */
class VolumeData {
  public:
    /** @brief 体数据块同步加载回调；须按 X 最快顺序填满请求块，不在后台修改 UI 缓存。 */
    using Loader = std::function<void(const VolumeBrick &, std::vector<double> &)>;
    /** @brief 共享体数据与 UI 线程 LRU 块缓存；异步加载结果须在 UI 边界发布。 */
    VolumeData(VolumeLayout layout, std::shared_ptr<const std::vector<double>> values);
    /** @brief 共享体数据与 UI 线程 LRU 块缓存；异步加载结果须在 UI 边界发布。 */
    VolumeData(VolumeLayout layout, Loader loader, std::size_t cacheBytes = 16 * 1024 * 1024,
               std::size_t brickEdge = 16);
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~VolumeData();
    /** @brief 借用体数据的网格布局配置。 */
    const VolumeLayout &layout() const;
    /** @brief 读取原始网格或体素标量，保留 NaN/Inf 缺失值。 */
    double value(std::size_t x, std::size_t y, std::size_t z) const;
    /** @brief 在世界位置采样体标量；边界外或缺失区域返回空。 */
    std::optional<double> sample(Vec3 world) const;
    /** @brief 计算世界位置处的体标量梯度。 */
    Vec3 gradient(Vec3 world) const;
    /** @brief 读取体数据当前缓存字节数。 */
    std::size_t cacheBytes() const;
    /** @brief 读取累计加载的体数据块数量。 */
    std::size_t loads() const;
    /** @brief 读取内容或视图版本，供外部缓存检测变化。 */
    std::uint64_t revision() const;
    /** @brief 递增修订并使与给定体块相交的缓存失效。 */
    void invalidate(const VolumeBrick &region);
    /** @brief 清空体数据的块缓存，不复制底层共享源数据。 */
    void clearCache();

  private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
/** @brief 传递函数的标量节点及 straight RGBA 值。 */
struct TransferStop {
    /** @brief 传递函数控制点对应的标量数值。 */
    double value = 0;
    /** @brief 控制点的 straight RGBA 颜色，各分量为 0..1。 */
    std::array<float, 4> rgba{0, 0, 0, 0};
};
/** Strictly increasing finite knots; RGBA linearly interpolated, clamped outside range. */
class TransferFunction {
  public:
    /** @brief 严格递增控制点定义的标量到 RGBA 传递函数；范围外使用端点颜色。 */
    explicit TransferFunction(std::vector<TransferStop> stops = {{0, {0, 0, 0, 0}}, {1, {1, 1, 1, 0.3f}}});
    /** @brief 插值标量对应的 RGBA；超出节点范围时使用端点颜色。 */
    std::array<float, 4> map(double value) const;
    /** @brief 借用按标量递增排列的传递函数控制点。 */
    const std::vector<TransferStop> &stops() const { return stops_; }

  private:
    std::vector<TransferStop> stops_;
};
/** @brief 体数据、传递函数与透明度校正参考步长。 */
struct VolumeLayer {
    /** @brief 共享拥有的体数据及其块缓存。 */
    std::shared_ptr<VolumeData> data;
    /** @brief 体标量到 RGBA 的传递函数。 */
    TransferFunction transfer;
    /** @brief 透明度校正所依据的世界参考步长。 */
    double referenceStep = 1;
};
/** @brief 世界空间切片原点、基向量、覆盖大小与采样分辨率。 */
struct SlicePlane {
    Vec3 origin /**< 切片平面起点的世界坐标。 */, u /**< 切片平面横向世界基向量。 */{1, 0, 0}, v /**< 切片平面纵向世界基向量。 */{0, 1, 0};
    double width /**< 切片沿 u 方向覆盖的世界长度。 */ = 1, height /**< 切片沿 v 方向覆盖的世界长度。 */ = 1;
    std::size_t columns /**< 横向采样列数。 */ = 64, rows /**< 纵向采样行数。 */ = 64;
};
/** @brief 在指定切片平面采样体数据生成几何；超出内存预算抛出异常。 */
Geometry3D volumeSlice(const VolumeData &volume, const SlicePlane &plane,
                       std::size_t budgetBytes = 64 * 1024 * 1024);
/** Shared cursor for axial views; world coordinates, finite and clamped to data bounds. */
class SliceLink {
  public:
    /** @brief 轴向切片共享的世界光标；位置约束在数据边界内。 */
    explicit SliceLink(VolumeLayout layout);
    /** @brief 设置共享世界光标；位置限制在体数据边界内。 */
    void setPosition(Vec3 point);
    /** @brief 读取多个切片共享的世界光标位置。 */
    Vec3 position() const { return position_; }
    /** @brief 读取内容或视图版本，供外部缓存检测变化。 */
    std::uint64_t revision() const { return revision_; }
    /** @brief 生成与指定法轴对应的轴向切片；轴索引为 0、1、2。 */
    SlicePlane plane(std::size_t normalAxis) const;

  private:
    VolumeLayout layout_;
    Vec3 position_;
    std::uint64_t revision_ = 0;
};
/** Consistent six-tetrahedron grid decomposition, shared edge vertices, normals toward increasing
 * scalar. Missing cubes skipped; boundary surfaces left open. Memory bound includes edge table.
 */
Geometry3D isoSurface(const VolumeData &volume, double level, std::size_t budgetBytes = 64 * 1024 * 1024);

} // namespace modules::plot
