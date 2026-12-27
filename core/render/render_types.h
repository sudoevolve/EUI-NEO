#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

namespace core {

/** @brief 图像纵横比及超出区域的处理方式。 */
enum class ImageFit {
    Cover /**< 保持比例铺满并裁剪多余图像。 */,
    Contain /**< 保持比例完整显示。 */,
    Stretch /**< 拉伸到区域宽高。 */
};

/** @brief 二维数值向量；单位由使用接口规定。 */
struct Vec2 {
    /** @brief 横向坐标，单位遵循所属类型。 */
    float x = 0.0f;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    float y = 0.0f;
};

/** @brief 三维数值向量；坐标系由使用接口规定。 */
struct Vec3 {
    /** @brief 横向坐标，单位遵循所属类型。 */
    float x = 0.0f;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    float y = 0.0f;
    /** @brief 深度坐标。 */
    float z = 0.0f;
};

/** @brief RGBA 浮点颜色，各分量通常为 0..1；支持从 HEX 构造。 */
struct Color {
    /** @brief 红色分量，0..1。 */
    float r = 1.0f;
    /** @brief 绿色分量，0..1。 */
    float g = 1.0f;
    /** @brief 蓝色分量，0..1。 */
    float b = 1.0f;
    /** @brief alpha 分量，0..1。 */
    float a = 1.0f;

    /** @brief 默认不透明白色，保留原有 RGBA 数值初始化语义。 */
    constexpr Color() = default;
    constexpr bool operator==(const Color& other) const {
        return r == other.r && g == other.g && b == other.b && a == other.a;
    }
    constexpr bool operator!=(const Color& other) const { return !(*this == other); }
    /** @brief 直接保存浮点 RGBA 分量，不钳制数值；省略的分量默认为 1。 */
    constexpr Color(float red, float green = 1.0f, float blue = 1.0f, float alpha = 1.0f)
        : r(red), g(green), b(blue), a(alpha) {}

    /** @brief 接受 `#RGB`、`#RGBA`、`#RRGGBB`、`#RRGGBBAA`；非法输入回退为透明黑。 */
    Color(std::string_view hex) : Color(fromHex(hex)) {}
    // 限定字符指针，避免 Color{0} 同时匹配 RGBA 数值和空指针。
    /** @brief 解析 NUL 结尾的 HEX 字符串；空指针或非法输入回退为透明黑。 */
    template<typename Char, std::enable_if_t<std::is_same_v<Char, char>, int> = 0>
    Color(const Char* hex) : Color(hex ? std::string_view(hex) : std::string_view{}) {}
    /** @brief 解析 HEX 字符串；非法输入回退为透明黑，不保留输入引用。 */
    Color(const std::string& hex) : Color(std::string_view(hex)) {}

    /** @brief 数值形式固定解释为 0xRRGGBB，alpha 默认为 1。 */
    static constexpr Color fromHex(std::uint32_t rgb) {
        return {((rgb >> 16) & 255) / 255.0f, ((rgb >> 8) & 255) / 255.0f,
                (rgb & 255) / 255.0f, 1.0f};
    }

    /** @brief 数值形式固定解释为 0xRRGGBBAA，包含透明度。 */
    static constexpr Color fromHexRgba(std::uint32_t rgba) {
        return {((rgba >> 24) & 255) / 255.0f, ((rgba >> 16) & 255) / 255.0f,
                ((rgba >> 8) & 255) / 255.0f, (rgba & 255) / 255.0f};
    }

    /** @brief 严格解析 HEX；失败返回 false 且不修改 output。不分配内存、不抛异常。 */
    static bool tryFromHex(std::string_view hex, Color& output) {
        if (hex.empty() || hex.front() != '#') return false;
        hex.remove_prefix(1);
        const bool shortForm = hex.size() == 3 || hex.size() == 4;
        if (!shortForm && hex.size() != 6 && hex.size() != 8) return false;
        std::uint32_t value = 0;
        for (char c : hex) {
            const int digit = c >= '0' && c <= '9' ? c - '0' :
                              c >= 'a' && c <= 'f' ? c - 'a' + 10 :
                              c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (digit < 0) return false;
            value = shortForm ? (value << 8) | (digit * 17) : (value << 4) | digit;
        }
        output = hex.size() == 3 || hex.size() == 6 ? fromHex(value) : fromHexRgba(value);
        return true;
    }

    /** @brief 解析 HEX 字符串；失败时返回透明黑，需要错误反馈时使用 tryFromHex。 */
    static Color fromHex(std::string_view hex) {
        Color result{0.0f, 0.0f, 0.0f, 0.0f};
        tryFromHex(hex, result);
        return result;
    }
};

/** @brief 左上原点的矩形；用于渲染区域、边界和命中判断。 */
struct Rect {
    /** @brief 相对父布局的逻辑横坐标。 */
    float x = 0.0f;
    /** @brief 相对父布局的逻辑纵坐标。 */
    float y = 0.0f;
    /** @brief 逻辑宽度。 */
    float width = 0.0f;
    /** @brief 逻辑高度。 */
    float height = 0.0f;

    /** @brief 按矩形边界判断点是否位于区域内，边界点也算命中。 */
    bool contains(double pointX, double pointY) const {
        return pointX >= x && pointX <= x + width &&
               pointY >= y && pointY <= y + height;
    }
};

/** @brief 两端颜色渐变方向。 */
enum class GradientDirection {
    Horizontal /**< 水平方向。 */ = 0,
    Vertical /**< 垂直方向。 */ = 1
};

/** @brief 两端颜色与方向组成的线性渐变配置。 */
struct Gradient {
    /** @brief 是否启用当前效果。 */
    bool enabled = false;
    /** @brief 渐变起点颜色。 */
    Color start = {1.0f, 1.0f, 1.0f, 1.0f};
    /** @brief 渐变终点颜色。 */
    Color end = {1.0f, 1.0f, 1.0f, 1.0f};
    /** @brief 渐变方向。 */
    GradientDirection direction = GradientDirection::Vertical;
};

/** @brief 描边宽度与颜色。 */
struct Border {
    /** @brief 边框线条宽度，与图元坐标使用相同单位。 */
    float width = 0.0f;
    /** @brief RGBA 绘制颜色。 */
    Color color = {1.0f, 1.0f, 1.0f, 1.0f};
};

/** @brief 阴影颜色、偏移、模糊与扩张配置，距离与图元使用相同单位。 */
struct Shadow {
    /** @brief 是否启用当前效果。 */
    bool enabled = false;
    /** @brief 阴影位置偏移。 */
    Vec2 offset = {0.0f, 4.0f};
    /** @brief 阴影或背景模糊半径。 */
    float blur = 8.0f;
    /** @brief 阴影扩张距离。 */
    float spread = 0.0f;
    /** @brief RGBA 绘制颜色。 */
    Color color = {0.0f, 0.0f, 0.0f, 0.28f};
    /** @brief 是否绘制为内阴影。 */
    bool inset = false;
};

/** @brief 图元的视觉变换；不改变布局占位，角度使用弧度。 */
struct Transform {
    /** @brief 视觉平移向量。 */
    Vec2 translate = {0.0f, 0.0f};
    /** @brief 视觉深度平移。 */
    float translateZ = 0.0f;
    /** @brief 横纵轴独立缩放比例；{1, 1} 表示不缩放。 */
    Vec2 scale = {1.0f, 1.0f};
    /** @brief 平面旋转弧度。 */
    float rotate = 0.0f;
    /** @brief 绕 X 轴旋转弧度。 */
    float rotateX = 0.0f;
    /** @brief 绕 Y 轴旋转弧度。 */
    float rotateY = 0.0f;
    /** @brief 变换原点的相对比例坐标。 */
    Vec2 origin = {0.5f, 0.5f};
    /** @brief 透视距离；0 不启用透视。 */
    float perspective = 0.0f;
};

/** @brief 用于二维投影的齐次变换矩阵，支持仿射与透视分量。 */
struct TransformMatrix {
    /** @brief 矩阵第一行第一列分量。 */
    float m00 = 1.0f;
    /** @brief 矩阵第一行第二列分量。 */
    float m01 = 0.0f;
    /** @brief 矩阵横向平移分量。 */
    float tx = 0.0f;
    /** @brief 矩阵第二行第一列分量。 */
    float m10 = 0.0f;
    /** @brief 矩阵第二行第二列分量。 */
    float m11 = 1.0f;
    /** @brief 矩阵纵向平移分量。 */
    float ty = 0.0f;
    /** @brief 齐次 W 的横向系数。 */
    float px = 0.0f;
    /** @brief 齐次 W 的纵向系数。 */
    float py = 0.0f;
    /** @brief 齐次 W 的常量系数。 */
    float pw = 1.0f;
};

/** @brief 以齐次矩阵变换二维点，包含透视除法。 */
inline Vec2 transformPoint(const TransformMatrix& matrix, float x, float y) {
    const float w = matrix.px * x + matrix.py * y + matrix.pw;
    const float invW = std::fabs(w) > 0.0001f ? 1.0f / w : 1.0f;
    return {
        (matrix.m00 * x + matrix.m01 * y + matrix.tx) * invW,
        (matrix.m10 * x + matrix.m11 * y + matrix.ty) * invW
    };
}

/** @brief 变换二维点并保留齐次 W 分量，供投影和裁剪使用。 */
inline Vec3 transformPointWithW(const TransformMatrix& matrix, float x, float y) {
    float w = matrix.px * x + matrix.py * y + matrix.pw;
    if (std::fabs(w) <= 0.0001f) {
        w = w < 0.0f ? -0.0001f : 0.0001f;
    }
    const float invW = 1.0f / w;
    return {
        (matrix.m00 * x + matrix.m01 * y + matrix.tx) * invW,
        (matrix.m10 * x + matrix.m11 * y + matrix.ty) * invW,
        w
    };
}

/** @brief 按系数插值两种 RGBA 颜色。 */
inline Color mixColor(const Color& from, const Color& to, float amount) {
    const float clampedAmount = std::clamp(amount, 0.0f, 1.0f);
    const float inverse = 1.0f - clampedAmount;
    return {
        from.r * inverse + to.r * clampedAmount,
        from.g * inverse + to.g * clampedAmount,
        from.b * inverse + to.b * clampedAmount,
        from.a * inverse + to.a * clampedAmount
    };
}

} // namespace core
