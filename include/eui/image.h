#pragma once

#include "eui/types.h"
#include "core/render/image_stream.h"
#include "core/render/gpu_image.h"

#include <string>

namespace eui {

/** @copydoc core::ImageFit */
using ImageFit = core::ImageFit;
/** @copydoc core::render::ImagePixelFormat */
using ImagePixelFormat = core::render::ImagePixelFormat;
/** @copydoc core::render::ImageColorSpace */
using ImageColorSpace = core::render::ImageColorSpace;
/** @copydoc core::render::ImageColorRange */
using ImageColorRange = core::render::ImageColorRange;
/** @copydoc core::render::ImageFrame */
using ImageFrame = core::render::ImageFrame;
/** @copydoc core::render::ImageStream */
using ImageStream = core::render::ImageStream;
/** @copydoc core::render::GpuApi */
using GpuApi = core::render::GpuApi;
/** @copydoc core::render::GpuDeviceInfo */
using GpuDeviceInfo = core::render::GpuDeviceInfo;
/** @copydoc core::render::GpuImageDescriptor */
using GpuImageDescriptor = core::render::GpuImageDescriptor;
/** @copydoc core::render::GpuImage */
using GpuImage = core::render::GpuImage;

namespace image {

/** @brief 在当前窗口 UI/渲染线程查询 GPU 互操作信息；没有活动后端时返回空信息。 */
GpuDeviceInfo gpuDevice();
/**
 * @brief 校验并借用外部 GPU 图像；无活动后端、设备不匹配或描述无效时返回 nullptr。
 * @note 不等待生产者，也不转换图像布局。必须满足 GpuImageDescriptor 的同步约定。
 */
std::shared_ptr<const GpuImage> importGpuImage(GpuImageDescriptor descriptor,
                                              std::shared_ptr<const void> lifetime);

/** @brief 查询图片来源是否已经可用；不会同步等待下载。 */
bool isSourceReady(const std::string& source);
/** @brief 查询图片来源是否已失败。 */
bool hasSourceFailed(const std::string& source);
/** @brief 请求重试失败的图片来源；返回是否接受重试。 */
bool retrySource(const std::string& source);
/** @brief 消费远程图片完成标记，供 UI 决定是否更新。 */
bool consumeRemoteImageReady();
/** @brief 提取来源图片的主题色；未就绪时返回 fallback，可通过 pending 识别等待状态。 */
Color themeColor(const std::string& source,
                 Color fallback,
                 bool flipVertically = false,
                 bool* pending = nullptr);

} // namespace image

} // namespace eui
