#pragma once
#include "modules/plot/data.h"

namespace modules::plot {

/** @brief 采集缓冲的交错整数样本格式。 */
enum class SampleFormat { UInt8 /**< 无符号 8 位样本。 */, Int16 /**< 本机字节序有符号 16 位样本。 */, UInt16 /**< 本机字节序无符号 16 位样本。 */ };

/** Compact, bounded, interleaved integer acquisition history. X is time in seconds.
 * 16-bit samples use native byte order; decode device endianness before publishing.
 */
class WaveformBuffer {
  public:
    /** @brief 采集通道数、格式、保留样本和块预算；配置校验在分配前完成。 */
    struct Config {
        /** @brief 每个采样时刻交错存储的通道数量。 */
        std::size_t channels = 2;
        /** @brief 每秒样本数。 */
        double sampleRate = 100000;
        /** @brief 希望保留的历史采样数，按完整块向上取整。 */
        std::size_t retainedSamples = 100000;
        /** @brief 每块交错采样数；至少 256 且为 2 的幂。 */
        std::size_t blockSamples = 4096; // Power of two, at least 256.
        /** @brief 给未释放旧快照预留的块数量；耗尽时写入产生背压。 */
        std::size_t spareBlocks = 16;    // Old snapshots pin blocks; exhaustion is explicit backpressure.
        /** @brief 采集块池总字节预算。 */
        std::size_t budgetBytes = 64ull * 1024 * 1024;
        /** @brief 像素或采样格式。 */
        SampleFormat format = SampleFormat::UInt8;
        /** Calculate rounded retention from seconds; validates against budget before allocation. */
        static Config forDuration(std::size_t channels, double sampleRate, double seconds,
                                  SampleFormat format = SampleFormat::UInt8,
                                  std::size_t budgetBytes = 64ull * 1024 * 1024);
        /** Explicit 250 MB/s, two-channel UInt8, five-second preset (~1.37 GB pool). */
        static Config dual125MS();
    };
    /** @brief 多个采集通道的原子快照；原始索引为 firstSample 加局部样本索引。 */
    struct Snapshot {
        std::uint64_t firstSample /**< 快照首个采样的全局序号。 */ = 0, nextSample /**< 快照末尾之后的全局采样序号。 */ = 0;
        /** @brief 按通道保存的不可变 Data 快照。 */
        std::vector<Data> channels;
        // Pick.index is local to this snapshot; firstSample + Pick.index is the acquisition index.
    };
    /** @brief 有界交错整数采集历史；完整块写入，旧快照共享块，容量不足通过背压报告。 */
    explicit WaveformBuffer(Config config);
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~WaveformBuffer();
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    WaveformBuffer(const WaveformBuffer&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    WaveformBuffer& operator=(const WaveformBuffer&) = delete;

    /** One complete interleaved block. Copies before return. False means no space: nothing accepted.
     * May run on an acquisition thread concurrently with snapshot(); multiple writers are serialized.
     * Callers must handle backpressure/retry, never silently discard an unaccepted block.
     * Invalid block size throws. No partial acceptance, allocation, or raw-history expansion.
     */
    bool tryAppend(const void* interleaved, std::size_t bytes);
    /** @brief 取得一个完整交错采集块的字节数。 */
    std::size_t blockBytes() const noexcept;
    /** @brief 借用采集缓冲的固定配置。 */
    const Config& config() const noexcept;
    /** Atomic channel snapshots. Retention rounds UP to full blocks. Old snapshots remain immutable. */
    Snapshot snapshot() const;
    /** Reserved block payload + extrema + block/pool bookkeeping (excludes consumer snapshots). */
    std::size_t reservedBytes() const noexcept;
    /** @brief 在分配前计算指定采集配置所需的保留内存预算。 */
    static std::size_t requiredBytes(const Config& config);

  private:
    struct State;
    std::unique_ptr<State> state_;
};

/** One producer's packet adapter. Accepts arbitrary byte chunks, including split 16-bit samples.
 * Return value is the accepted byte prefix; retry the remainder on backpressure. A buffered full
 * block can be retried with flush(). Partial blocks stay pending until completed; no zero padding.
 * Do not mix writers/direct tryAppend calls into the same buffer while this adapter is in use.
 */
class WaveformInput {
  public:
    /** @brief 单生产者采集包适配器；缓存拆分的样本字节，调用方处理未接受的后缀。 */
    explicit WaveformInput(std::shared_ptr<WaveformBuffer> buffer);
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    WaveformInput(const WaveformInput&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    WaveformInput& operator=(const WaveformInput&) = delete;
    /** @brief 写入任意长度采集字节块；返回接受的前缀长度，背压时调用方重试剩余部分。 */
    std::size_t write(const void* bytes, std::size_t count);
    /** @brief 重试提交已缓冲的完整采集块；不补零提交未满块。 */
    bool flush();
    /** @brief 读取当前尚未提交的采集字节数。 */
    std::size_t pendingBytes() const noexcept { return used_; }

  private:
    std::shared_ptr<WaveformBuffer> buffer_;
    std::vector<std::uint8_t> pending_;
    std::size_t used_ = 0;
};
} // namespace modules::plot
