#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace core::render {

/** @brief CPU 图像帧的字节及平面布局。 */
enum class ImagePixelFormat {
    RGBA8 /**< 紧密或带 stride 的 RGBA 8 位主平面。 */,
    BGRA8 /**< BGRA 8 位主平面。 */,
    NV12 /**< 8 位 Y 与交错 UV 两平面 4:2:0。 */,
    I420 /**< 8 位 Y、U、V 三平面 4:2:0。 */,
    P010 /**< 高 10 位有效的 16 位 Y 与交错 UV 两平面 4:2:0。 */,
};

/** @brief YUV 转换所采用的色彩矩阵标准。 */
enum class ImageColorSpace {
    BT601 /**< BT.601 色彩转换矩阵。 */,
    BT709 /**< BT.709 色彩转换矩阵。 */,
    BT2020 /**< BT.2020 色彩转换矩阵。 */,
};

/** @brief 图像编码值使用的限幅或全幅范围。 */
enum class ImageColorRange {
    Limited /**< 视频限幅编码范围。 */,
    Full /**< 全幅编码范围。 */,
};

/** @brief 拥有像素数据与格式信息的图像帧；stride、平面和色彩信息必须匹配。 */
struct ImageFrame {
    /** @brief 共享只读主平面像素；布局必须满足 format 与 stride。 */
    std::shared_ptr<const std::vector<std::uint8_t>> pixels;
    /** @brief 图像像素宽度。 */
    std::uint32_t width = 0;
    /** @brief 图像像素高度。 */
    std::uint32_t height = 0;
    /** @brief 主平面每行字节数。 */
    std::uint32_t stride = 0;
    /** @brief 像素或采样格式。 */
    ImagePixelFormat format = ImagePixelFormat::RGBA8;
    /** @brief 生产者提供的图像帧序号。 */
    std::uint64_t sequence = 0;
    /** @brief 共享只读第二平面；半平面或分平面含义由像素格式决定。 */
    std::shared_ptr<const std::vector<std::uint8_t>> plane1;
    /** @brief 共享只读第三平面；I420 等分平面格式使用。 */
    std::shared_ptr<const std::vector<std::uint8_t>> plane2;
    /** @brief 第二平面每行字节数。 */
    std::uint32_t stride1 = 0;
    /** @brief 第三平面每行字节数。 */
    std::uint32_t stride2 = 0;
    /** @brief YUV 到 RGB 转换所采用的色彩矩阵。 */
    ImageColorSpace colorSpace = ImageColorSpace::BT709;
    /** @brief 编码值使用的色阶范围。 */
    ImageColorRange colorRange = ImageColorRange::Limited;

    /** @brief 检查像素格式、尺寸、各平面容量与 stride 是否可安全读取。 */
    bool valid() const;
    /** @brief 把当前帧转为紧密 RGBA8 输出；格式或平面布局无效时返回 false。 */
    bool convertToRgba8(std::vector<std::uint8_t>& output) const;
};

// Thread-safe producer/consumer mailbox for decoded image frames. The queue
// is intentionally bounded so a slow renderer cannot accumulate latency.
/** @brief 跨线程提交帧的有界共享通道；渲染方消费最新帧并丢弃过期积压。 */
class ImageStream {
public:
    /** @brief 跨线程提交帧的有界共享通道；渲染方消费最新帧并丢弃过期积压。 */
    explicit ImageStream(std::size_t capacity = 2);

    /**
     * @brief 提交有效图像帧到有界队列；队列拥挤时丢弃旧帧，失败返回 false。
     * @param frame 共享只读像素帧；提交后不得原地改写其像素。
     * @return 帧通过校验并被队列接受时返回 true。
     * @note 生产线程和渲染消费线程可并发调用；不等待 GPU 上传。
     */
    bool submit(ImageFrame frame);
    /**
     * @brief 取出最新帧并丢弃更早的积压；队列为空返回 nullopt。
     * @return 最新帧，或空队列时的 nullopt；更早积压被丢弃。
     */
    std::optional<ImageFrame> consumeLatest();
    /** @brief 线程安全地查询是否有尚未消费的图像帧。 */
    bool hasPendingFrame() const;
    /** @brief 取得图像队列的容量上限。 */
    std::size_t capacity() const { return capacity_; }

private:
    std::size_t capacity_;
    mutable std::mutex mutex_;
    std::deque<ImageFrame> frames_;
};

} // namespace core::render
