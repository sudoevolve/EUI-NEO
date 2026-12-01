#pragma once

#include "modules/plot/geometry.h"
#include "eui/image.h"

#include <memory>

namespace modules::plot {

/** @brief 绘图资源预算；超额时抛出 std::length_error，不截断数据。 */
struct Budget {
    /** @brief 顶点缓冲字节预算。 */
    std::size_t vertexBytes = 64 * 1024 * 1024;
    /** @brief 离屏纹理字节预算。 */
    std::size_t textureBytes = 64 * 1024 * 1024;
};

/** @brief 一次同色三角形批次。 */
struct Batch {
    /** @brief 已经映射的三角形顶点数组。 */
    std::vector<Vertex> vertices;
    /** @brief RGBA 绘制颜色。 */
    std::array<float, 4> color;
};

/**
 * @brief 可选模块的离屏渲染器；仅在创建它的窗口 UI/渲染线程使用。
 *
 * GPU 类型隐藏在实现内。OpenGL 与 Vulkan 均 GPU 光栅化二维三角批次；Vulkan 对不足 8 位
 * 子像素精度的设备使用 CPU 参考光栅器保持覆盖契约。三维/体数据当前仍使用 CPU 参考渲染。
 * 必须在窗口设备销毁前 release()；UI 持有的图像引用由核心外部图像接口延迟退休。
 */
class Renderer {
  public:
    /** @brief 二维绘图离屏渲染器；由创建它的窗口 UI/渲染线程使用。 */
    explicit Renderer(Budget budget = {});
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~Renderer();
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Renderer(const Renderer&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Renderer& operator=(const Renderer&) = delete;
    /** @brief 按逻辑尺寸绘制到物理像素纹理，复用缓冲容量；颜色为 straight RGBA。 */
    void render(const std::vector<Batch>& batches, double width, double height, double dpi = 1);
    /** @brief Upload top-left RGBA8 software-rendered pixels; no continuous ImageStream polling. */
    void uploadRgba(std::uint32_t width, std::uint32_t height, const std::vector<std::uint8_t>& rgba);
    /** @brief 返回只读纹理引用；尚未渲染或释放后为空。 */
    std::shared_ptr<const eui::GpuImage> image() const;
    /** @brief 每次成功绘制后增加，用于 image.texture() 的内容失效。 */
    std::uint64_t revision() const noexcept;
    /** @brief 释放模块持有的 GPU 资源与容量，可在同设备重新使用。 */
    void release();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace modules::plot
