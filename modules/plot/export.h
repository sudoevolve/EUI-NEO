#pragma once

#include "modules/plot/geometry.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace modules::plot {

/** @brief 导出场景中带位置、字号与颜色的 UTF-8 文本。 */
struct ExportText {
    /** @brief 数据或世界位置；导出场景使用目标图面坐标。 */
    Point position;
    /** @brief UTF-8 显示文本。 */
    std::string text;
    /** @brief 逻辑字号，由渲染阶段应用 DPI 与 UI 缩放。 */
    float fontSize = 12;
    /** @brief RGBA 绘制颜色。 */
    std::array<float, 4> color{1, 1, 1, 1};
    /** @brief SVG/PDF 的目标文字宽度；0 使用输出字体的自然宽度，栅格导出忽略此值。 */
    double width = 0;
};
/** @brief 导出场景中的折线或填充多边形。 */
struct ExportPath {
    /** @brief 保持声明顺序的路径点列。 */
    std::vector<Point> points;
    /** @brief 是否把路径末点连接回起点。 */
    bool closed = false;
    /** @brief 是否填充闭合路径内部。 */
    bool filled = false;
    /** @brief RGBA 绘制颜色。 */
    std::array<float, 4> color{1, 1, 1, 1};
    /** @brief 绘制逻辑线宽。 */
    float lineWidth = 1;
    /** @brief 同一填充中的独立子路径；用于连续三角网格，避免逐面抗锯齿接缝。 */
    std::vector<std::vector<Point>> subpaths;
};
/** @brief 导出场景中的 RGBA8 像素与目标放置矩形。 */
struct ExportRaster {
    /** @brief 数据或世界位置；导出场景使用目标图面坐标。 */
    Point position;
    double width /**< 区域横向跨度；物理像素或数据单位由所属类型定义。 */ = 1, height /**< 区域纵向跨度；物理像素或数据单位由所属类型定义。 */ = 1;
    std::uint32_t pixelWidth /**< 原始栅格像素宽度。 */ = 0, pixelHeight /**< 原始栅格像素高度。 */ = 0;
    /** @brief RGBA 像素或传递函数分量；值域由元素类型规定。 */
    std::vector<std::uint8_t> rgba;
};
/** @brief 与窗口和 GPU 无关的二维导出场景。 */
struct ExportScene {
    /** @brief 区域横向跨度；物理像素或数据单位由所属类型定义。 */
    double width = 1;
    /** @brief 区域纵向跨度；物理像素或数据单位由所属类型定义。 */
    double height = 1;
    /** @brief 背景填充色。 */
    std::array<float, 4> background{0, 0, 0, 1};
    /** @brief 按绘制顺序排列的导出路径图层。 */
    std::vector<ExportPath> paths;
    /** @brief 导出场景的文本图层。 */
    std::vector<ExportText> texts;
    /** @brief 导出场景的栅格图层。 */
    std::vector<ExportRaster> rasters;
};

/** @brief 导出 SVG 路径、UTF-8 文本及内嵌栅格，保留 RGBA 透明度；非法数值抛出 std::invalid_argument。 */
void writeSvg(const ExportScene& scene, const std::string& filename);
/** @brief 导出 PDF 路径、Helvetica 文本及栅格，保留透明度；不嵌入 Unicode 字体。 */
void writePdf(const ExportScene& scene, const std::string& filename);
/** @brief Raster layers and UTF-8 text to PNG; requires an explicit font file, rejects paths.
 * Coordinates/font sizes are pixels at the requested export size. No complex-script shaping.
 */
void writeRasterPng(const ExportScene& scene, const std::string& filename, const std::string& fontFile,
                    double dpi = 96, std::size_t budgetBytes = 128 * 1024 * 1024);
/** @brief 写出 RGBA8 行优先像素；DPI 仅记录为 PNG 物理像素密度元数据。 */
void writePng(const std::string& filename, std::uint32_t width, std::uint32_t height,
              const std::vector<std::uint8_t>& rgba, double dpi = 96);

} // namespace modules::plot
