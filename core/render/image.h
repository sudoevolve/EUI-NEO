#pragma once

#include "core/render/render_types.h"
#include "core/render/image_stream.h"
#include "core/render/gpu_image.h"

#include <cstdint>
#include <memory>
#include <string>

namespace core {

/** @brief 图片绘制对象；复用来源缓存并按当前窗口后端管理资源。 */
class ImagePrimitive {
public:
    /** @brief 图片绘制对象；复用来源缓存并按当前窗口后端管理资源。 */
    ImagePrimitive();
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~ImagePrimitive();

    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    ImagePrimitive(const ImagePrimitive&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    ImagePrimitive& operator=(const ImagePrimitive&) = delete;
    /** @brief 转移对象所持资源；源对象不再拥有已转出的资源。 */
    ImagePrimitive(ImagePrimitive&&) noexcept;
    /** @brief 替换当前对象的值或转移资源；返回当前对象引用。 */
    ImagePrimitive& operator=(ImagePrimitive&&) noexcept;

    /** @brief 在当前窗口上下文初始化所需资源；失败返回 false。 */
    bool initialize();
    /** @brief 释放实例的字体、纹理或绘制资源；在所属渲染环境销毁前调用。 */
    void destroy();

    /** @brief 替换图片来源，后续更新阶段准备或复用来源资源。 */
    void setSource(const std::string& source);
    /** @brief 绑定共享图像帧通道。 */
    void setStream(const std::shared_ptr<render::ImageStream>& stream);
    /** @brief 绑定外部 GPU 图像与内容 revision。 */
    void setGpuImage(const std::shared_ptr<const render::GpuImage>& image, std::uint64_t revision = 0);
    /** @brief 使用稳定缓存键绑定 SVG 源文档。 */
    void setSvgSource(const std::string& key, const std::string& svg);
    /** @brief 切换图像纹理的纵向翻转。 */
    void setFlipVertically(bool value);
    /** @brief 指定图片绘制区域的位置与尺寸；与传入渲染空间使用相同坐标单位。 */
    void setBounds(float x, float y, float width, float height);
    /** @brief 设置与图像像素相乘的 RGBA 调色值。 */
    void setTint(const Color& tint);
    /** @brief 设置图片显示区域的逻辑圆角半径。 */
    void setCornerRadius(float radius);
    /** @brief 设置模糊半径；使用逻辑单位。 */
    void setBlur(float blur);
    /** @brief 设置不透明度；0 为透明，1 为完全不透明。 */
    void setOpacity(float opacity);
    /** @brief 设置图像的视觉变换，不改变来源像素。 */
    void setTransform(const Transform& transform);
    /** @brief 设置最终视觉投影矩阵。 */
    void setTransformMatrix(const TransformMatrix& matrix);
    /** @brief 选择图像在布局框内的缩放与裁剪策略。 */
    void setFit(ImageFit fit);
    /** @brief 指定 cover 裁剪所使用的逻辑视口尺寸与偏移。 */
    void setCoverViewport(bool enabled, const Vec2& canvasSize, const Vec2& viewportOffset);

    /** @brief 更新图像来源对应的纹理，返回内容是否发生变化。 */
    bool updateTexture();
    /** @brief 查询来源是否仍有异步加载工作。 */
    bool hasPendingLoad() const;
    /** @brief 查询是否仍存在需要后续帧推进的动画或动态内容。 */
    bool isAnimating() const;
    /** @brief 查询保留层纹理是否已经可用。 */
    bool isRetainedLayerReady() const;
    /** @brief 取得图像内容版本，供绘制缓存识别更新。 */
    std::uint64_t contentVersion() const;
    /** @brief 在当前窗口渲染上下文绘制；窗口宽高使用 framebuffer 像素。 */
    void render(int windowWidth, int windowHeight);

    /** @brief 查询图片来源是否已经可用；不会同步等待下载。 */
    static bool isSourceReady(const std::string& source);
    /** @brief 查询图片来源是否已失败。 */
    static bool hasSourceFailed(const std::string& source);
    /** @brief 请求重试失败的图片来源；返回是否接受重试。 */
    static bool retrySource(const std::string& source);
    /** @brief 消费远程图片完成标记，供 UI 决定是否更新。 */
    static bool consumeRemoteImageReady();
    /** @brief 开始图片资源的本帧缓存维护。 */
    static void beginRenderFrame();
    /** @brief 释放当前渲染环境的共享图片纹理缓存。 */
    static void releaseCachedTextures();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace core
