#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace modules::plot {
namespace detail {
struct DataStorage;
}
class WaveformBuffer;

/** @brief 原始数据坐标；非有限分量代表缺失点，不会被转换为零。 */
struct Point {
    /** @brief 横向坐标，单位遵循所属类型。 */
    double x = 0;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    double y = 0;
};

/** Valid original sample extent; extrema ties use the first original index. */
struct DataSummary {
    std::size_t valid /**< 有效原始样本数量。 */ = 0, minYIndex /**< Y 最小值对应的最早原始索引。 */ = 0, maxYIndex /**< Y 最大值对应的最早原始索引。 */ = 0;
    Point min /**< 数值范围或包围盒下界。 */, max /**< 数值范围或包围盒上界。 */;
};

/**
 * @brief 不可变 XY 数据快照，保留原始顺序和索引。
 *
 * 快照可跨线程只读共享。更新返回新快照，旧快照保持有效；调用方在 UI 更新边界
 * 应用异步计算结果。内部块由快照共享拥有，不向调用方暴露可写数据。
 */
class Data {
  public:
    /** @brief Data 单块的原始样本容量。 */
    static constexpr std::size_t blockCapacity = 4096;

    /** @brief 创建空数据，不注入默认样本。 */
    Data();
    /** @brief 复制独立 XY 数组；长度不同抛出 std::invalid_argument。 */
    Data(const std::vector<double>& x, const std::vector<double>& y);
    /** @brief 返回原始样本数，包括缺失点。 */
    std::size_t size() const noexcept;
    /** @brief 读取原始点；越界抛出 std::out_of_range。 */
    Point at(std::size_t index) const;
    /** @brief 读取指定原始样本的 X 值；索引与 Data::at 一致。 */
    double xAt(std::size_t index) const;
    /** @brief 返回版本号；每次非空更新加一，溢出抛出 std::overflow_error。 */
    std::uint64_t revision() const noexcept;
    /** @brief 追加样本；复制末尾未满块及新增数据，已有完整块继续共享。 */
    Data append(const std::vector<double>& x, const std::vector<double>& y) const;
    /** @brief 替换指定区间，只复制受影响块；非法区间抛出 std::out_of_range。 */
    Data replace(std::size_t first, const std::vector<double>& x, const std::vector<double>& y) const;
    /** @brief 导出全部原始样本，包括缺失点，不经过显示降采样。 */
    std::vector<Point> points() const;
    /** @brief 返回只读块数，用于资源预算与测试。 */
    std::size_t blockCount() const noexcept;
    /** @brief 返回块的稳定身份；仅用于判断快照间复用，不得解引用。 */
    const void* blockIdentity(std::size_t block) const;
    /** Cached hierarchical summary of [first,end). */
    DataSummary summary(std::size_t first, std::size_t end) const;
    /** @brief 查询有效 X 数据是否满足有序索引条件。 */
    bool orderedX() const noexcept;
    /** First X >= value (or > value for upper=true); requires orderedX(). */
    std::size_t boundX(double value, bool upper = false) const;
    /** @brief 取得非有限原始样本的索引，不返回显示降采样点。 */
    std::vector<std::size_t> missingIndices() const;

  private:
    friend class WaveformBuffer;
    explicit Data(std::shared_ptr<const detail::DataStorage> storage, std::uint64_t revision);
    std::shared_ptr<const detail::DataStorage> storage_;
    std::uint64_t revision_ = 0;
};

} // namespace modules::plot
