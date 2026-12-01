#pragma once

#include "core/render/render_types.h"
#include "core/render/text_types.h"

#include <memory>
#include <cstdint>
#include <string>
#include <vector>

namespace core {

/** @brief 共用文本排版与字形绘制对象；在窗口渲染上下文内准备和绘制。 */
class TextPrimitive {
public:
    /** @brief 已栅格化字形的尺寸、偏移与 atlas UV。 */
    struct Glyph {
        /** @brief 字形的横向逻辑前进距离。 */
        float advance = 0.0f;
        /** @brief 字形相对基线的横向偏移。 */
        float xOffset = 0.0f;
        /** @brief 字形相对基线的纵向偏移。 */
        float yOffset = 0.0f;
        /** @brief 区域宽度，单位遵循所属类型。 */
        float width = 0.0f;
        /** @brief 区域高度，单位遵循所属类型。 */
        float height = 0.0f;
        /** @brief atlas 左边界 U 坐标。 */
        float u0 = 0.0f;
        /** @brief atlas 上边界 V 坐标。 */
        float v0 = 0.0f;
        /** @brief atlas 右边界 U 坐标。 */
        float u1 = 0.0f;
        /** @brief atlas 下边界 V 坐标。 */
        float v1 = 0.0f;
        /** @brief 字形是否来自彩色 atlas。 */
        bool colored = false;
    };

    /** @brief 排版字形的来源字节区间、字形键与 advance。 */
    struct ShapedGlyph {
        /** @brief 用于查找字形 atlas 条目的内部缓存键。 */
        std::uint64_t key = 0;
        /** @brief Unicode codepoint。 */
        unsigned int codepoint = 0;
        /** @brief 字形来源起始 UTF-8 字节偏移。 */
        int byteStart = 0;
        /** @brief 字形来源结束 UTF-8 字节偏移，不包含该位置。 */
        int byteEnd = 0;
        /** @brief 字形的横向逻辑前进距离。 */
        float advance = 0.0f;
        /** @brief 字形相对基线的横向偏移。 */
        float xOffset = 0.0f;
        /** @brief 字形相对基线的纵向偏移。 */
        float yOffset = 0.0f;
    };

    /** @brief UTF-8 字节位置与逻辑横向光标停靠点，和绘制使用相同字体回退。 */
    struct TextMetrics {
        /** @brief 当前字体与字号下完整文本的横向 advance 宽度。 */
        float width = 0.0f;
        /** @brief 光标停靠点对应的 UTF-8 字节偏移。 */
        std::vector<int> byteIndices;
        /** @brief 与 byteIndices 一一对应的横向逻辑光标位置。 */
        std::vector<float> caretX;
    };

    /** @brief 共用文本排版与字形绘制对象；在窗口渲染上下文内准备和绘制。 */
    TextPrimitive();
    /** @brief 共用文本排版与字形绘制对象；在窗口渲染上下文内准备和绘制。 */
    TextPrimitive(float x, float y);
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~TextPrimitive();

    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    TextPrimitive(const TextPrimitive&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    TextPrimitive& operator=(const TextPrimitive&) = delete;
    /** @brief 转移对象所持资源；源对象不再拥有已转出的资源。 */
    TextPrimitive(TextPrimitive&&) noexcept;
    /** @brief 替换当前对象的值或转移资源；返回当前对象引用。 */
    TextPrimitive& operator=(TextPrimitive&&) noexcept;

    /** @brief 在当前窗口上下文初始化所需资源；失败返回 false。 */
    bool initialize();
    /** @brief 释放实例的字体、纹理或绘制资源；在所属渲染环境销毁前调用。 */
    void destroy();

    /** @brief 设置文本绘制锚点，与渲染坐标使用相同单位；按水平和垂直对齐解释。 */
    void setPosition(float x, float y);
    /** @brief 替换 UTF-8 原文并使相关排版缓存失效。 */
    void setText(const std::string& text);
    /** @brief 设置字体族或字体文件；无法加载时按字体栈回退。 */
    void setFontFamily(const std::string& fontFamily);
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    void setFontSize(float fontSize);
    /** @brief 设置字体粗细请求，常用 400 为正常、700 为粗体。 */
    void setFontWeight(int fontWeight);
    /** @brief 指定当前图元颜色；分量使用 0..1 的 RGBA。 */
    void setColor(const Color& color);
    /** @brief 设置文本排版宽度；配合 wrap 或 overflow 生效，非正值不限制。 */
    void setMaxWidth(float maxWidth);
    /** @brief 允许按排版宽度换行；关闭时仍保留原文中的显式换行。 */
    void setWrap(bool wrap);
    /** @brief 设置宽度溢出策略；宽度使用 setMaxWidth。 */
    void setOverflow(core::overflow value);
    /** @brief 最多显示 count 行；非正数表示不限行。 */
    void setMaxLines(int count);
    /** @brief 设置文本相对绘制锚点的水平对齐方式。 */
    void setHorizontalAlign(HorizontalAlign align);
    /** @brief 设置文本相对绘制锚点的垂直对齐方式。 */
    void setVerticalAlign(VerticalAlign align);
    /** @brief 指定每行逻辑高度；0 使用字号推导的默认行高。 */
    void setLineHeight(float lineHeight);
    /** @brief 替换文本排版及颜色配置，必要时重建字体或布局。 */
    void setStyle(const TextStyle& style);
    /** @brief 设置以给定原点进行的视觉缩放，不重新测量内容。 */
    void setVisualScale(float originX, float originY, float scale);
    /** @brief 设置字形视觉变换与变换原点参照矩形，不改变排版测量。 */
    void setTransform(const Transform& transform, const Rect& frame);
    /** @brief 设置最终视觉投影矩阵。 */
    void setTransformMatrix(const TransformMatrix& matrix);

    /** @brief 借用当前文本样式及完整原文，修改或销毁对象后不应继续保存此引用。 */
    const TextStyle& style() const;
    /** @brief 读取文字绘制锚点位置，按水平和垂直对齐解释。 */
    Vec2 position() const;
    /** @brief 取得当前排版尺寸；必要时重新排版。 */
    Vec2 measuredSize();
    /** @brief 是否因宽度或行数限制隐藏了内容；原始 style().text 保持完整。 */
    bool isTruncated();
    /** @brief 测量单段文本的逻辑 advance 宽度，使用与绘制相同的字体回退。 */
    static float measureTextWidth(const std::string& text,
                                  const std::string& fontFamily = {},
                                  float fontSize = 16.0f,
                                  int fontWeight = 400);
    /**
     * @brief 取得 UTF-8 字节偏移与光标停靠位置，不要求创建渲染窗口。
     * @param text UTF-8 原文；byteIndices 中的位置是字节偏移，不是字符序号。
     * @param fontFamily 字体族或字体文件；空值使用默认字体栈。
     * @param fontSize 测量字号，结果与该字号使用同一坐标尺度。
     * @param fontWeight 字体粗细请求。
     * @return 原始文本宽度和一一对应的字节边界、横向停靠位置。
     */
    static TextMetrics measureTextMetrics(const std::string& text,
                                          const std::string& fontFamily = {},
                                          float fontSize = 16.0f,
                                          int fontWeight = 400);
    /** @brief 按样式测量文本宽高；换行、overflow 和 maxLines 使用共用排版规则。 */
    static Vec2 measureTextSize(const TextStyle& style);
    // Changes when the default font configuration changes; metric caches may key on it.
    /** @brief 取得默认字体配置版本，可用于应用测量缓存键。 */
    static std::uint64_t fontConfigurationRevision();
    /** @brief 指定全局默认文本与图标字体，更新字体配置版本并清除测量缓存。 */
    static void setDefaultFontFiles(const std::string& textFontFile, const std::string& iconFontFile);

    /** @brief 准备字形 atlas 与顶点；在窗口的渲染上下文中调用。 */
    void prepare();
    /** @brief 在当前窗口渲染上下文绘制；窗口宽高使用 framebuffer 像素。 */
    void render(int windowWidth, int windowHeight);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace core
