#pragma once

#include <cstdint>
#include <memory>
#include <utility>

namespace core::render {

/** @brief 外部图像所属的渲染 API，不表示跨 API 资源共享。 */
enum class GpuApi { None /**< 不启用该类型或标志。 */, OpenGL /**< OpenGL 后端或图像。 */, Vulkan /**< Vulkan 后端或图像。 */ };

/**
 * @brief 当前窗口的 GPU 设备信息。仅在该窗口的 UI/渲染线程使用原生句柄。
 * identity 用于拒绝其他窗口/设备的资源；不延长设备生命周期。
 * Vulkan 句柄以整数保存，公共头不依赖 Vulkan SDK。
 */
struct GpuDeviceInfo {
    /** @brief 图像或设备所属渲染 API，不代表跨 API 共享。 */
    GpuApi api = GpuApi::None;
    /** @brief 框架设备身份，用于拒绝跨窗口或跨设备的外部资源。 */
    std::uint64_t identity = 0;
    /** @brief 借用的 Vulkan instance 句柄。 */
    std::uintptr_t instance = 0;
    /** @brief 借用的 Vulkan physical device 句柄。 */
    std::uintptr_t physicalDevice = 0;
    /** @brief 借用的设备信息或句柄，不延长设备寿命。 */
    std::uintptr_t device = 0;
    /** @brief 借用的图形队列句柄。 */
    std::uintptr_t graphicsQueue = 0;
    /** @brief 图形队列所属 family 索引。 */
    std::uint32_t graphicsQueueFamily = 0;
};

/**
 * @brief 借用的二维颜色纹理。尺寸为像素，使用 straight alpha。
 * OpenGL: texture 为当前上下文中的 GL_TEXTURE_2D，支持 RGBA8/RGB8/sRGB。
 * Vulkan: imageView 为同设备、单采样、可线性采样的二维颜色视图，必须保持
 * SHADER_READ_ONLY_OPTIMAL 布局，归属 graphicsQueueFamily。
 * 生产者负责在 UI 提交前完成同队列写入和写入到 fragment sampling 的 barrier。
 */
struct GpuImageDescriptor {
    /** @brief 借用的设备信息或句柄，不延长设备寿命。 */
    GpuDeviceInfo device;
    /** @brief 图像像素宽度。 */
    int width = 0;
    /** @brief 图像像素高度。 */
    int height = 0;
    /** @brief 借用的 OpenGL 二维颜色纹理句柄。 */
    std::uint32_t texture = 0;
    /** @brief 借用的 Vulkan 颜色 image view 句柄。 */
    std::uint64_t imageView = 0;
};

/**
 * @brief 不可变的外部纹理描述及其生命周期引用，不复制或上传像素。
 * lifetime 负责持有并释放原生纹理及 Vulkan imageView/memory。框架不直接删除原生纹理，
 * 会保留引用至最后一次 GPU 使用结束。应用仍须在设备销毁前释放自己持有的引用。
 * 内容更新须同步 GPU 读写，并递增 image.texture() 的 revision；不能仅修改句柄。
 */
class GpuImage {
public:
    /** @brief 借用外部 GPU 图像的共享包装；保持 lifetime，不负责替生产者同步。 */
    GpuImage(GpuImageDescriptor descriptor, std::shared_ptr<const void> lifetime)
        : descriptor_(std::move(descriptor)), lifetime_(std::move(lifetime)) {}
    /** @brief 借用不可变外部图像描述；共享对象销毁后引用失效。 */
    const GpuImageDescriptor& descriptor() const { return descriptor_; }
    /** @brief 检查引用、设备身份、尺寸及对应 API 的图像句柄是否完整。 */
    bool valid() const {
        return lifetime_ && descriptor_.device.identity != 0 &&
            descriptor_.width > 0 && descriptor_.height > 0 &&
            ((descriptor_.device.api == GpuApi::OpenGL && descriptor_.texture != 0) ||
             (descriptor_.device.api == GpuApi::Vulkan && descriptor_.device.device != 0 &&
              descriptor_.imageView != 0));
    }
private:
    GpuImageDescriptor descriptor_;
    std::shared_ptr<const void> lifetime_;
};

} // namespace core::render
