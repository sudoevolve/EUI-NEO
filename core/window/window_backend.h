#pragma once

#include "core/window/window_types.h"

#include <string>

namespace core::window {

/** @brief 按请求创建原生窗口；失败返回空句柄，使用 destroyWindow 释放。 */
Handle createWindow(const WindowCreateRequest& request);
/** @brief 销毁原生窗口；应先释放依赖该窗口的 GPU 与输入资源。 */
void destroyWindow(Handle window);
/** @brief 查询后端对应的原生互操作句柄，不转移其所有权。 */
NativeWindowInfo nativeWindowInfo(Handle window);
/** @brief 读取系统应用深色主题偏好；不支持或读取失败时返回 false。 */
bool systemDarkMode(bool& dark);
/** @brief 设置原生窗口深浅装饰；不支持或设置失败时返回 false。 */
bool setWindowDarkMode(Handle window, bool dark);
#if defined(EUI_WINDOW_BACKEND_SDL2)
/** @brief 查询 SDL2 Linux X11 窗口的 Xft.dpi / 96 缩放；非 X11 后端返回 0。 */
float x11ContentScale(Handle window);
#endif

/** @brief 查询当前图形上下文的缓存身份。 */
ContextKey currentContextKey();
/** @brief 读取窗口后端提供的单调时间，单位为秒。 */
double timeSeconds();
/** @brief 唤醒正在等待事件的窗口主循环。 */
void postEmptyEvent();

/** @brief 读取原生窗口客户区中的指针坐标；缩放由调用方按窗口度量处理。 */
void getCursorPosition(Handle window, double& x, double& y);
/** @brief 读取系统剪贴板文本，无法读取时返回空串。 */
std::string clipboardText(Handle window);
/** @brief 把 UTF-8 文本提交到系统剪贴板。 */
void setClipboardText(const std::string& text);

/** @brief 创建后端标准光标；调用方在不再使用时 destroyCursor。 */
CursorHandle createStandardCursor(CursorType type);
/** @brief 指定指针悬停在交互节点上时的光标形状。 */
void setCursor(Handle window, CursorHandle cursor);
/** @brief 释放 createStandardCursor 创建的光标句柄。 */
void destroyCursor(CursorHandle cursor);

/** @brief 设置窗口 RGBA8 图标；width/height 为像素，调用期间 pixels 必须有效。 */
void setWindowIcon(Handle window, int width, int height, unsigned char* pixels);
/** @brief 提供 IME 候选框的窗口定位矩形，单位遵循窗口输入桥接接口。 */
void setImeCursorRect(Handle window, float x, float y, float width, float height);
// Reports whether the created framebuffer actually carries alpha (GLFW
// honors the transparent request; SDL2 and compositor-less X11 do not).
/** @brief 查询实际 framebuffer 是否支持 alpha；请求透明并不保证后端支持。 */
bool framebufferTransparent(Handle window);
// Hand an interactive move/resize to the window manager (EWMH
// _NET_WM_MOVERESIZE on X11 or xdg_toplevel on bundled GLFW/Wayland). Per-frame
// programmatic moves arrive as ConfigureRequests and can be clamped back into
// the workarea, so undecorated windows should delegate title-bar drags this
// way. Wayland calls require an xdg-shell-backed window and an active left
// pointer press. Returns false when the current platform/backend cannot
// delegate; callers keep their own fallback.
/** @brief 把拖动交给窗口管理器；Wayland 需当前有效左键按下 serial，不支持返回 false。 */
bool beginWindowMove(Handle window);
/** @brief 把指定边或角的交互缩放交给窗口管理器；不支持返回 false。 */
bool beginWindowResize(Handle window, WindowResizeEdge edge);
/** @brief 为窗口安装框架输入桥接，交由窗口入口调用。 */
void installInputCallbacks(Handle window);
/** @brief 卸载窗口输入桥接，销毁窗口前调用。 */
void uninstallInputCallbacks(Handle window);
/** @brief 按指针比例转换并收集当前窗口的触摸输入。 */
void pollTouchInput(Handle window, float pointerScale);
/** @brief 清理当前窗口触点与手势状态，窗口销毁前调用。 */
void resetTouchInput(Handle window);
/** @brief 查询平台 IME 组合文本和是否仍在组合；不支持时返回 false。 */
bool queryImeComposition(Handle window, std::string& text, bool& composing);

} // namespace core::window
