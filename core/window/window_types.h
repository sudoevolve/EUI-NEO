#pragma once

#include <string>

namespace core::window {

/** @brief 框架窗口的不透明借用句柄；由窗口后端创建并销毁。 */
using Handle = void*;
/** @brief 当前图形上下文的稳定比较键，仅用于区分缓存。 */
using ContextKey = void*;
/** @brief 后端光标的不透明句柄；调用方用 destroyCursor 释放。 */
using CursorHandle = void*;

/** @brief 原生后端支持的标准光标种类。 */
enum class CursorType {
    Arrow /**< 标准箭头光标。 */,
    Hand /**< 可点击手形光标。 */
};

// Edge or corner that starts a compositor-mediated resize. The values match
// the EWMH _NET_WM_MOVERESIZE SIZE_* directions (0-7); move is 8.
/** @brief 交给窗口管理器执行交互缩放的边或角。 */
enum class WindowResizeEdge {
    TopLeft /**< 左上角。 */,
    Top /**< 上侧位置。 */,
    TopRight /**< 右上角。 */,
    Right /**< 右方向键或右侧位置。 */,
    BottomRight /**< 右下角。 */,
    Bottom /**< 下侧位置。 */,
    BottomLeft /**< 左下角。 */,
    Left /**< 左方向键或左侧位置。 */
};

/** @brief 原生窗口使用的图形 API。 */
enum class RenderApi {
    OpenGL /**< OpenGL 后端或图像。 */,
    Vulkan /**< Vulkan 后端或图像。 */
};

/** @brief 创建原生窗口的尺寸、装饰、缩放与渲染 API 请求。 */
struct WindowCreateRequest {
    /** @brief 区域宽度，单位遵循所属类型。 */
    int width = 0;
    /** @brief 区域高度，单位遵循所属类型。 */
    int height = 0;
    /** @brief 横向坐标，单位遵循所属类型。 */
    int x = 0;
    /** @brief 纵向坐标，单位遵循所属类型。 */
    int y = 0;
    /** @brief 是否显式指定初始位置。 */
    bool positionSet = false;
    /** @brief 最小区域宽度，0 不限制。 */
    int minWidth = 0;
    /** @brief 最小区域高度，0 不限制。 */
    int minHeight = 0;
    /** @brief 最大客户区宽度，使用原生窗口单位；0 表示不限制。 */
    int maxWidth = 0;
    /** @brief 最大区域高度，0 不限制。 */
    int maxHeight = 0;
    /** @brief 标题文本。 */
    const char* title = "";
    /** @brief 平台应用标识。 */
    std::string appId;
    // App runners defer visibility until their first valid frame is ready.
    /** @brief 是否显示当前对象。 */
    bool visible = true;
    /** @brief 是否允许交互调整窗口尺寸。 */
    bool resizable = true;
    /** @brief 是否请求高 DPI framebuffer。 */
    bool highDpi = true;
    /** @brief 是否请求系统窗口装饰。 */
    bool decorated = true;
    /** @brief 是否请求带 alpha 的 framebuffer，实际支持需查询窗口。 */
    bool transparent = false;
    /** @brief 是否请求窗口置顶。 */
    bool alwaysOnTop = false;
    /** @brief 是否请求最大化启动。 */
    bool maximized = false;
    /** @brief 是否阻止父窗口输入。 */
    bool modal = false;
    /** @brief 借用的父窗口句柄，不转移所有权。 */
    Handle parent = nullptr;
    /** @brief 窗口使用的渲染 API。 */
    RenderApi renderApi = RenderApi::OpenGL;
};

/** @brief 供平台互操作使用的原生窗口与显示连接句柄。 */
struct NativeWindowInfo {
    /** @brief 借用的框架窗口句柄。 */
    Handle handle = nullptr;
    /** @brief 平台原生窗口句柄。 */
    void* platformWindow = nullptr;
    /** @brief 平台原生显示连接句柄。 */
    void* platformDisplay = nullptr;
    /** @brief 平台原生视图句柄。 */
    void* platformView = nullptr;
};

} // namespace core::window
