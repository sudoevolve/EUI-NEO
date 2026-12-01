#pragma once

#include <memory>
#include <string>

namespace core::audio {

// A small streaming player intended for app music, narration, and sound beds.
// All control functions are expected to run on the UI thread.
/** @brief 流式音频播放器，拥有解码与播放资源；控制操作在 UI 线程调用。 */
class Player {
public:
    /** @brief 流式音频播放器，拥有解码与播放资源；控制操作在 UI 线程调用。 */
    Player();
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~Player();

    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Player(const Player&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Player& operator=(const Player&) = delete;
    /** @brief 转移对象所持资源；源对象不再拥有已转出的资源。 */
    Player(Player&&) noexcept;
    /** @brief 替换当前对象的值或转移资源；返回当前对象引用。 */
    Player& operator=(Player&&) noexcept;

    // Opens an audio file without starting it. MP3, WAV, FLAC, and OGG support
    // is provided by miniaudio's built-in decoders.
    /** @brief 载入音频文件但不自动播放；失败返回 false 并可查询 error。 */
    bool load(const std::string& path);
    /** @brief 开始或继续音频播放；未加载或设备操作失败返回 false。 */
    bool play();
    /** @brief 暂停音频并保留当前播放游标。 */
    bool pause();
    /** @brief 停止音频播放并把游标恢复到起点。 */
    bool stop();
    /**
     * @brief 把播放游标移动到给定秒数，失败返回 false。
     * @param seconds 目标秒数，限制在 0 到 durationSeconds()。
     * @return 已加载且底层定位成功时返回 true。
     */
    bool seek(double seconds);
    /** @brief 释放当前音频与解码资源。 */
    void unload();

    /** @brief 查询是否已有可播放的音频资源。 */
    bool loaded() const;
    /** @brief 查询当前音频是否正在播放。 */
    bool playing() const;
    /** @brief 查询音频是否自然播放到结尾。 */
    bool finished() const;
    /** @brief 查询当前音频播放游标，单位为秒。 */
    double positionSeconds() const;
    /** @brief 查询已加载音频总时长，单位为秒。 */
    double durationSeconds() const;
    /** @brief 借用最近一次失败的错误信息；后续操作可能更新其内容。 */
    const std::string& error() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace core::audio
