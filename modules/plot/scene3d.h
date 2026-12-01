#pragma once

#include "modules/plot/field.h"

#include <limits>
#include <memory>

namespace modules::plot {
namespace detail { struct GpuSceneData; }
class GpuSceneRenderer3D;

/** @brief 三维数值向量；坐标系由使用接口规定。 */
struct Vec3 {
    double x /**< 横向坐标，单位遵循所属类型。 */ = 0, y /**< 纵向坐标，单位遵循所属类型。 */ = 0, z /**< 深度坐标。 */ = 0;
    /** @brief 按 0、1、2 索引访问 x、y、z；当前实现的其他索引也映射到 z。 */
    double operator[](std::size_t i) const { return i == 0 ? x : i == 1 ? y : z; }
    /** @brief 按 0、1、2 索引访问 x、y、z；当前实现的其他索引也映射到 z。 */
    double &operator[](std::size_t i) { return i == 0 ? x : i == 1 ? y : z; }
};
/** @brief 按分量相加三维向量。 */
Vec3 operator+(Vec3 a, Vec3 b);
/** @brief 按分量相减三维向量。 */
Vec3 operator-(Vec3 a, Vec3 b);
/** @brief 按标量缩放三维向量。 */
Vec3 operator*(Vec3 a, double b);
/** @brief 按标量除三维向量。 */
Vec3 operator/(Vec3 a, double b);
/** @brief 计算三维向量点积。 */
double dot(Vec3 a, Vec3 b);
/** @brief 计算三维向量叉积。 */
Vec3 cross(Vec3 a, Vec3 b);
/** @brief 计算三维向量长度。 */
double length(Vec3 a);
/** @brief 计算单位向量；零长度或非有限向量抛出 std::invalid_argument。 */
Vec3 normalized(Vec3 a);
/** @brief 查询向量各分量是否为有限数。 */
bool finite(Vec3 a);

/** @brief 有限且有序的世界空间包围盒。 */
struct Bounds3D {
    Vec3 min /**< 数值范围或包围盒下界。 */{-1, -1, -1}, max /**< 数值范围或包围盒上界。 */{1, 1, 1};
    /** @brief 校验几何、相机或网格约束；非法值通过异常报告，不静默截断。 */
    void validate() const;
    /** @brief 判断世界点是否在三维边界内。 */
    bool contains(Vec3 p) const;
};
/** @brief 世界空间射线的起点与方向。 */
struct Ray3D {
    Vec3 origin /**< 世界网格或射线起点坐标。 */, direction /**< 世界空间射线方向。 */;
};
/** @brief 世界点投影后的物理像素位置与相机深度。 */
struct Projected3D {
    /** @brief 左上原点物理像素位置。 */
    Point pixel;
    /** @brief 投影或像素深度。 */
    double depth = 0;
};
/** @brief 三维相机正交或透视投影。 */
enum class Projection3D { Orthographic /**< 正交投影。 */, Perspective /**< 透视投影。 */ };

/** Double precision world camera; rays and projection use top-left physical pixels. */
struct Camera3D {
    /** @brief 相机观察目标的世界位置。 */
    Vec3 target;
    double yaw /**< 水平环绕角，单位为弧度。 */ = 0.65, pitch /**< 纵向环绕角，单位为弧度。 */ = 0.4, distance /**< 透视相机观察点到 target 的世界距离。 */ = 5;
    double verticalSpan /**< 正交相机纵向世界范围。 */ = 3, fieldOfView /**< 透视纵向视场角，单位为度。 */ = 45;
    double nearPlane /**< 近裁剪面距离。 */ = 0.001, farPlane /**< 远裁剪面距离。 */ = 10000;
    /** @brief 正交或透视投影模式。 */
    Projection3D projection = Projection3D::Orthographic;
    /** @brief 校验几何、相机或网格约束；非法值通过异常报告，不静默截断。 */
    void validate() const;
    /** @brief 计算当前相机观察点的世界坐标。 */
    Vec3 eye() const;
    /** @brief 把左上原点的物理像素坐标转换为世界空间射线。 */
    Ray3D ray(Point pixel, double width, double height) const;
    /** @brief 把世界点投影到左上原点的物理像素区域；不可投影时返回空。 */
    std::optional<Projected3D> project(Vec3 point, double width, double height) const;
    /** @brief 以弧度增量改变 yaw 与 pitch；pitch 限制在两极之间，非法数抛异常。 */
    void orbit(double horizontal, double vertical);
    /** @brief 按视图坐标平移；具体缩放由当前轴或相机范围决定。 */
    void pan(double horizontal, double vertical);
    /** @brief 按倍率改变视图范围或相机距离；倍率须为有效正数。 */
    void zoom(double factor);
    /** @brief 根据数据或世界边界调整自动视图。 */
    void fit(Bounds3D bounds);
};

/** @brief 三维几何的面、线或点拓扑。 */
enum class Primitive3D { Triangles /**< 三角形面。 */, Lines /**< 独立线段。 */, Points /**< 独立点。 */ };
/** Immutable when shared with a scene. Missing positions break lines and suppress faces. */
struct Geometry3D {
    /** @brief 三维几何图元种类或拾取图元索引。 */
    Primitive3D primitive = Primitive3D::Triangles;
    /** @brief 世界坐标顶点数组。 */
    std::vector<Vec3> positions;
    /** @brief 与顶点对应的法向量数组。 */
    std::vector<Vec3> normals;
    /** @brief 逐顶点标量数组。 */
    std::vector<double> scalars;
    /** @brief 逐顶点 RGBA 色数组。 */
    std::vector<std::array<float, 4>> colors;
    /** @brief 三角形原始顶点索引三元组。 */
    std::vector<std::array<std::size_t, 3>> triangles;
    /** @brief 线段原始顶点索引二元组。 */
    std::vector<std::array<std::size_t, 2>> lines;
    // Optional mapping from generated vertices to source samples (volume: x-fast voxel index).
    /** @brief 生成顶点对应的源样本索引；体数据使用 X 最快体素索引。 */
    std::vector<std::size_t> sourceIndices;
    /** @brief 校验几何、相机或网格约束；非法值通过异常报告，不静默截断。 */
    void validate() const;
    /** @brief 计算三维几何数组的字节占用。 */
    std::size_t bytes() const;
};
/** @brief 把等长 XYZ 数据转换为折线或散点几何；缺失点保留断开语义。 */
Geometry3D curve3D(const std::vector<double> &x, const std::vector<double> &y, const std::vector<double> &z,
                   bool scatter = false);
/** @brief 由规则直角网格构建曲面或线框几何。 */
Geometry3D surface3D(const RectilinearField &field, bool wireframe = false);
/** @brief 把指定等值线投影到固定世界 z 平面。 */
Geometry3D contourProjection3D(const ScalarField &field, const std::vector<double> &levels, double z);
/** @brief 根据几何拓扑重算顶点法向量。 */
void computeNormals(Geometry3D &geometry);

/** @brief 三维物体的颜色、光照和世界空间线点半径。 */
struct Material3D {
    /** @brief RGBA 绘制颜色。 */
    std::array<float, 4> color{0.25f, 0.7f, 1, 1};
    /** @brief 标量到 RGBA 的映射配置。 */
    ColorScale colorScale;
    bool scalarColors /**< 是否使用逐顶点标量色阶。 */ = false, lighting /**< 是否计算光照。 */ = true, cullBackFaces /**< 是否剔除背面。 */ = false;
    /** @brief 环境光权重。 */
    double ambient = 0.25;
    // Lines are world-space capsules, points are spheres; independent of resolution.
    /** @brief 线段胶囊与点球的世界半径，不随分辨率改变。 */
    double radius = 0.008;
};
/** @brief 共享不可变几何与独立材质、显隐状态组成的场景对象。 */
struct Object3D {
    /** @brief 共享不可变三维几何快照。 */
    std::shared_ptr<const Geometry3D> geometry;
    /** @brief 物体独立的材质参数。 */
    Material3D material;
    /** @brief 是否显示当前对象。 */
    bool visible = true;
};
/** @brief 位于世界空间的文本标注。 */
struct Annotation3D {
    /** @brief 数据或世界位置；导出场景使用目标图面坐标。 */
    Vec3 position;
    /** @brief UTF-8 显示文本。 */
    std::string text;
};
/** @brief 三维拾取结果，包括原始物体、图元和源样本索引。 */
struct Pick3D {
    std::size_t object /**< 场景对象索引。 */ = 0, primitive /**< 三维几何图元种类或拾取图元索引。 */ = 0, sourceIndex /**< 拾取位置对应的源样本索引。 */ = 0;
    Vec3 position /**< 数据或世界位置；导出场景使用目标图面坐标。 */, normal /**< 命中位置的世界法向量。 */;
    /** @brief 命中三角形的重心权重。 */
    std::array<double, 3> weights{1, 0, 0};
    /** @brief 距离，单位遵循所在坐标空间。 */
    double distance = 0;
};

class VolumeData;
struct VolumeLayer;
/** Scene snapshots share source arrays; submit mutations on the owning UI thread. */
struct Scene3D {
    /** @brief 场景中的物体集合。 */
    std::vector<Object3D> objects;
    /** @brief 共享的体绘制图层。 */
    std::shared_ptr<const VolumeLayer> volume;
    /** @brief 当前区域边界。 */
    Bounds3D bounds;
    bool showAxes /**< 是否显示三维坐标轴。 */ = true, clipToBounds /**< 是否按世界包围盒裁剪。 */ = true;
    /** @brief 世界空间光照方向。 */
    Vec3 lightDirection{1, 2, 3};
};
/** @brief 可序列化的相机、色阶和标注状态，不包含源数据。 */
struct ViewState3D {
    /** @brief 相机视图状态。 */
    Camera3D camera;
    /** @brief 标量到 RGBA 的映射配置。 */
    ColorScale colorScale;
    /** @brief 数据或世界空间文本标注。 */
    std::vector<Annotation3D> annotations;
};
// Versioned text format; no source arrays, pointers, or GPU resources are serialized.
/** @brief 把视图状态序列化为带版本文本；不包含原始数据或 GPU 句柄。 */
std::string saveView3D(const ViewState3D &state);
/** @brief 由带版本文本恢复视图状态，不恢复原始数据。 */
ViewState3D restoreView3D(const std::string &text);

/** @brief 三维渲染的内存、射线片段、采样步长和背景预算。 */
struct RenderSettings3D {
    /** @brief 渲染工作区字节预算。 */
    std::size_t workingBytes = 128 * 1024 * 1024;
    /** @brief 单条射线最大相交片段数量。 */
    std::size_t maxFragmentsPerRay = 4096;
    // World-space sampling distance, opacity correction uses VolumeLayer::referenceStep.
    /** @brief 体采样世界距离。 */
    double volumeStep = 0.04;
    /** @brief 单条射线最大体采样步数。 */
    std::size_t maxStepsPerRay = 100000;
    /** @brief 背景填充色。 */
    std::array<float, 4> background{0.04f, 0.05f, 0.07f, 1};
    /** @brief 三维坐标包围盒与刻度线颜色。 */
    std::array<float, 4> axesColor{.5f, .55f, .65f, 1};
};
/** @brief CPU 渲染结果，包含左上原点 RGBA8 像素、深度与统计。 */
struct Rendered3D {
    std::uint32_t width /**< 区域横向跨度；物理像素或数据单位由所属类型定义。 */ = 0, height /**< 区域纵向跨度；物理像素或数据单位由所属类型定义。 */ = 0;
    /** @brief RGBA 像素或传递函数分量；值域由元素类型规定。 */
    std::vector<std::uint8_t> rgba;
    /** @brief 投影或像素深度。 */
    std::vector<double> depth;
    /** @brief 本次渲染用时，单位为毫秒。 */
    double milliseconds = 0;
    std::size_t rays /**< 本次渲染的射线数量。 */ = 0, volumeSamples /**< 本次体采样次数。 */ = 0;
};
/** Reference ray renderer with BVH geometry, exact surface ordering and sampled volume integration.
 * No graphics context required. Capacity errors throw length_error; never truncate fragments.
 */
class SceneRenderer3D {
  public:
    /** @brief 不依赖图形上下文的 CPU 参考射线渲染器；容量不足抛出异常，不截断片段。 */
    explicit SceneRenderer3D(Scene3D scene, RenderSettings3D settings = {});
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~SceneRenderer3D();
    /** @brief 转移对象所持资源；源对象不再拥有已转出的资源。 */
    SceneRenderer3D(SceneRenderer3D &&) noexcept;
    /** @brief 替换当前对象的值或转移资源；返回当前对象引用。 */
    SceneRenderer3D &operator=(SceneRenderer3D &&) noexcept;
    /** @brief 按相机与物理像素尺寸生成渲染结果；CPU 参考渲染不要求窗口上下文。 */
    Rendered3D render(const Camera3D &camera, std::uint32_t width, std::uint32_t height) const;
    /** @brief 按相机射线拾取原始场景物体，未命中返回空。 */
    std::optional<Pick3D> pick(const Camera3D &camera, Point pixel, double width, double height) const;

  private:
    friend class GpuSceneRenderer3D;
    detail::GpuSceneData gpuData() const;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace modules::plot
