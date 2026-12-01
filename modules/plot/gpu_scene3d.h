#pragma once

#include "modules/plot/scene3d.h"
#include "modules/plot/renderer.h"

namespace modules::plot {
namespace detail {
// RGBA32F buffer records; positions are translated/scaled in double before float conversion.
struct GpuSceneData {
    Vec3 origin;
    double scale = 1;
    bool representable = true;
    std::vector<std::array<float, 4>> nodes, primitives;
    Scene3D scene;
    RenderSettings3D settings;
};
} // namespace detail
/** OpenGL 3.3 BVH ray renderer. CPU reference remains responsible for exact source picking/export.
 * GPU storage is lazy and reused across camera/DPI changes. release() precedes device destruction.
 */
class GpuSceneRenderer3D {
  public:
    /** @brief 窗口所属的三维 GPU 渲染器；持有资源预算，必须在设备销毁前 release。 */
    explicit GpuSceneRenderer3D(Budget budget = {});
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~GpuSceneRenderer3D();
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    GpuSceneRenderer3D(const GpuSceneRenderer3D&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    GpuSceneRenderer3D& operator=(const GpuSceneRenderer3D&) = delete;
    // false means the scene exceeds GPU precision/storage limits; caller may use the CPU reference.
    /** @brief 在当前窗口的 OpenGL 上下文中渲染三维场景；超出 GPU 精度或存储限制时返回 false。 */
    bool render(const SceneRenderer3D& scene, std::uint64_t sceneRevision, const Camera3D& camera,
                std::uint32_t width, std::uint32_t height);
    /** @brief 取得最近完成的共享 GPU 图像；尚未渲染或已释放时为空。 */
    std::shared_ptr<const eui::GpuImage> image() const;
    /** @brief 读取内容或视图版本，供外部缓存检测变化。 */
    std::uint64_t revision() const;
    /** @brief 读取三维渲染器累计资源上传次数。 */
    std::size_t uploads() const;
    /** @brief 读取最近渲染图像指定像素的深度。 */
    double depthAt(std::uint32_t x, std::uint32_t y) const;
    /** @brief 在设备仍有效时释放渲染器持有的 GPU 资源与容量。 */
    void release();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace modules::plot
