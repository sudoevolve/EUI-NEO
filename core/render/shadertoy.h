#pragma once

#include "core/render/render_types.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace core::render {

/** @brief 每个 pass 支持的输入通道数量。 */
inline constexpr std::size_t kShaderToyChannelCount = 4;
/** @brief 图定义支持的自定义 uniform 容量。 */
inline constexpr std::size_t kShaderToyCustomUniformCount = 16;
/** @brief Shadertoy 输入来源类型。 */
enum class ShaderToyChannelKind {
    None /**< 不启用该类型或标志。 */,
    Image /**< 图片文件输入通道。 */,
    Buffer /**< 其他命名 pass 输出。 */,
    Self /**< 当前 pass 的上一帧输出。 */
};
/** @brief 自定义 uniform 的标量或向量类型。 */
enum class ShaderToyUniformKind { Float /**< 单精度标量。 */, Vec2 /**< 两个浮点分量。 */, Vec3 /**< 三个浮点分量。 */, Vec4 /**< 四个浮点分量。 */, Int /**< 整数标量。 */ };
/** @brief 着色器源码来自文件还是内联内容。 */
enum class ShaderToySourceKind { File /**< 从文件加载源码。 */, Inline /**< 使用内联源码。 */ };

/** @brief Shadertoy 输入通道，可引用图片、其他 pass 或自身上一帧。 */
struct ShaderToyChannel {
    /** @brief 当前数据的类型标记。 */
    ShaderToyChannelKind kind = ShaderToyChannelKind::None;
    /** @brief 图像或通道资源来源。 */
    std::string source;

    /** @brief 构造空输入通道。 */
    static ShaderToyChannel none();
    /** @brief 构造本地图片输入通道，不创建 UI 图片节点。 */
    static ShaderToyChannel image(std::string path);
    /** @brief 引用另一个命名 pass 的输出作为输入通道。 */
    static ShaderToyChannel buffer(std::string passName);
    /** @brief 引用当前 pass 的上一帧输出，形成反馈通道。 */
    static ShaderToyChannel self();
};

/** @brief 带类型的自定义 uniform；values 按向量分量保存。 */
struct ShaderToyUniform {
    /** @brief 用于查找或绑定的稳定名称。 */
    std::string name;
    /** @brief 当前数据的类型标记。 */
    ShaderToyUniformKind kind = ShaderToyUniformKind::Float;
    /** @brief 标量或向量分量数组。 */
    std::array<float, 4> values{};
};

/** @brief 一个 fragment pass 的名称、源码位置、SPIR-V 路径与四路输入。 */
struct ShaderToyPass {
    /** @brief 用于查找或绑定的稳定名称。 */
    std::string name;
    /** @brief 着色器源来自文件还是内联字符串。 */
    ShaderToySourceKind sourceKind = ShaderToySourceKind::File;
    /** @brief fragment 源文件路径。 */
    std::string fragmentPath;
    /** @brief 内联 fragment 源码。 */
    std::string fragmentSource;
    /** @brief 预编译 SPIR-V 文件路径。 */
    std::string spirvPath;
    /** @brief 输入通道集合。 */
    std::array<ShaderToyChannel, kShaderToyChannelCount> channels{};
};

/** @brief 有序 pass 与自定义 uniform 集合；通过校验后由渲染后端执行。 */
struct ShaderToyGraph {
    /** @brief 按声明顺序保存的渲染 pass。 */
    std::vector<ShaderToyPass> passes;
    /** @brief 自定义 uniform 集合。 */
    std::vector<ShaderToyUniform> uniforms;

    /** @brief 添加文件源码 pass 并返回引用；继续添加 pass 可能使引用失效。 */
    ShaderToyPass& addPass(std::string name, std::string fragmentPath, std::string spirvPath = {});
    /** @brief 添加内联 fragment pass；Vulkan 使用提供的 SPIR-V 文件。 */
    ShaderToyPass& addInlinePass(std::string name,
                                std::string fragmentSource,
                                std::string spirvPath,
                                std::string sourceName = {});
    /** @brief 按 pass 名与从 0 开始的通道索引设置输入。 */
    ShaderToyGraph& setChannel(const std::string& passName, std::size_t channel, ShaderToyChannel input);
    /** @brief 添加或更新同名自定义 uniform，类型由重载确定。 */
    ShaderToyGraph& setUniform(std::string name, float value);
    /** @brief 添加或更新同名自定义 uniform，类型由重载确定。 */
    ShaderToyGraph& setUniform(std::string name, const Vec2& value);
    /** @brief 添加或更新同名自定义 uniform，类型由重载确定。 */
    ShaderToyGraph& setUniform(std::string name, const Vec3& value);
    /** @brief 添加或更新同名自定义 uniform，类型由重载确定。 */
    ShaderToyGraph& setUniform(std::string name, const Color& value);
    /** @brief 添加或更新同名自定义 uniform，类型由重载确定。 */
    ShaderToyGraph& setUniform(std::string name, int value);
    /** @brief 按名称查找 pass，未找到返回 nullptr；graph 改变可能使指针失效。 */
    const ShaderToyPass* findPass(const std::string& name) const;
    /** @brief 按名称查找 pass，未找到返回 nullptr；graph 改变可能使指针失效。 */
    ShaderToyPass* findPass(const std::string& name);
};

/** @brief Shadertoy 图校验、编译及资源错误类别。 */
enum class ShaderToyErrorCode {
    None /**< 没有错误。 */,
    EmptyGraph /**< 未定义任何 pass。 */,
    EmptyPassName /**< pass 名为空。 */,
    DuplicatePassName /**< pass 名重复。 */,
    MissingFragmentPath /**< 缺少 fragment 源文件路径。 */,
    MissingBufferPass /**< 引用了不存在的 pass。 */,
    BufferReferencesSelf /**< 错误地用普通 buffer 引用自身。 */,
    EmptyImagePath /**< 图片通道路径为空。 */,
    InvalidUniformName /**< uniform 名不合法。 */,
    ReservedUniformName /**< uniform 名与内置名称冲突。 */,
    DuplicateUniformName /**< uniform 名重复。 */,
    TooManyUniforms /**< 自定义 uniform 数量超限。 */,
    SourceReadFailed /**< 读取着色器源码失败。 */,
    ShaderCompileFailed /**< 着色器编译失败。 */,
    ShaderLinkFailed /**< 着色器链接失败。 */,
    ResourceCreationFailed /**< GPU 资源创建失败。 */,
    Unsupported /**< 当前后端不支持该操作。 */
};

/** @brief 着色器图校验、编译或资源创建错误，保留 pass 与源位置。 */
struct ShaderToyError {
    /** @brief 错误类别或错误码。 */
    ShaderToyErrorCode code = ShaderToyErrorCode::None;
    /** @brief 发生错误的界面元素 id。 */
    std::string elementId;
    /** @brief 发生错误的着色器 pass 名称。 */
    std::string passName;
    /** @brief 错误发生的编译或处理阶段。 */
    std::string stage;
    /** @brief 错误对应的源码路径。 */
    std::string sourcePath;
    /** @brief 错误对应的源码行号；0 表示未定位。 */
    int line = 0;
    /** @brief 提示正文。 */
    std::string message;

    /** @brief 查询是否存在着色器错误，None 返回 false。 */
    explicit operator bool() const { return code != ShaderToyErrorCode::None; }
};

/** @brief 着色器图的全部校验错误；空错误列表表示通过。 */
struct ShaderToyValidationResult {
    /** @brief 本次校验发现的错误列表。 */
    std::vector<ShaderToyError> errors;
    /** @brief 查询图校验错误列表是否为空。 */
    bool valid() const { return errors.empty(); }
};

/** @brief 每帧提供给 Shadertoy 的时钟、日期、鼠标与通道状态。 */
struct ShaderToyFrameData {
    /** @brief 从播放起点累计的秒数。 */
    float time = 0.0f;
    /** @brief 本帧经过秒数。 */
    float deltaTime = 0.0f;
    /** @brief 当前帧率。 */
    float frameRate = 0.0f;
    /** @brief 从播放起点累计的帧号。 */
    int frame = 0;
    /** @brief 年月日与当日秒数。 */
    std::array<float, 4> date{};
    /** @brief Shadertoy 鼠标位置及按下状态。 */
    std::array<float, 4> mouse{};
    /** @brief 各输入通道的时间游标。 */
    std::array<float, kShaderToyChannelCount> channelTime{};
    /** @brief 每秒样本数。 */
    float sampleRate = 44100.0f;
    /** @brief 用于区分同帧提交的标记。 */
    std::uint64_t frameToken = 0;
};

/** @brief 检查 pass 名、通道依赖和 uniform 定义，返回全部已发现的错误。 */
ShaderToyValidationResult validateShaderToyGraph(const ShaderToyGraph& graph);
/** @brief 解析图定义 JSON，按 baseDirectory 解析相对资源路径，失败返回 false 并填充错误。 */
bool parseShaderToyGraphJson(const std::string& json,
                             const std::string& baseDirectory,
                             ShaderToyGraph& graph,
                             ShaderToyError& error);
/** @brief 从 JSON 文件加载图定义；相对资源以文件目录解析。 */
bool loadShaderToyGraphJson(const std::string& path,
                            ShaderToyGraph& graph,
                            ShaderToyError& error);
/** @brief 计算图定义内容的比较键，用于识别配置变化。 */
std::uint64_t shaderToyGraphHash(const ShaderToyGraph& graph);
/** @brief 计算着色器资源配置键，用于识别需要重建的资源。 */
std::uint64_t shaderToyResourceHash(const ShaderToyGraph& graph);
/** @brief 计算错误内容的稳定比较键，用于避免重复通知。 */
std::uint64_t shaderToyErrorHash(const ShaderToyError& error);
/** @brief 由 fragment 路径推导默认 SPIR-V 文件路径。 */
std::string shaderToyDefaultSpirvPath(const std::string& fragmentPath);
/** @brief 加载并展开着色器源文件，失败时通过错误参数返回原因。 */
bool loadShaderToySource(const std::string& path, std::string& source, ShaderToyError& error);
/** @brief 按 pass 的内联或文件模式取得源码，失败时填充 ShaderToyError。 */
bool resolveShaderToySource(const ShaderToyPass& pass,
                            std::string& source,
                            ShaderToyError& error);
/** @brief 将用户 fragment 源码规范化为框架支持的 Shadertoy 入口。 */
std::string normalizeShaderToySource(const std::string& source);
/** @brief 为 fragment 源码补齐 OpenGL 所需的入口与 uniform 声明。 */
std::string wrapShaderToyOpenGL(const std::string& source,
                                const std::vector<ShaderToyUniform>& uniforms = {});
/** @brief 为 fragment 源码补齐 Vulkan 所需的入口与 uniform 布局。 */
std::string wrapShaderToyVulkan(const std::string& source,
                                const std::vector<ShaderToyUniform>& uniforms = {});
/** @brief 识别不能被自定义 uniform 覆盖的内置名称。 */
bool isShaderToyReservedUniform(const std::string& name);

} // namespace core::render
