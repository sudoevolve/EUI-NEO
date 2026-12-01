#pragma once

#include "core/window/window_backend.h"
#include "core/window/window_types.h"

namespace eui::window {

/** @copydoc core::window::ContextKey */
using ContextKey = core::window::ContextKey;
/** @copydoc core::window::CursorHandle */
using CursorHandle = core::window::CursorHandle;
/** @copydoc core::window::CursorType */
using CursorType = core::window::CursorType;
/** @copydoc core::window::Handle */
using Handle = core::window::Handle;
/** @copydoc core::window::WindowResizeEdge */
using WindowResizeEdge = core::window::WindowResizeEdge;

// Hand an interactive move/resize to the window manager (EWMH
// _NET_WM_MOVERESIZE on X11 or xdg_toplevel on bundled GLFW/Wayland).
// Wayland calls require an xdg-shell-backed window and an active left pointer
// press; they can be issued from the EUI onPress handler before release.
// Returns false when the current platform/backend cannot delegate; callers
// keep their own fallback.
/** @brief 把拖动交给窗口管理器；Wayland 需当前有效左键按下 serial，不支持返回 false。 */
using core::window::beginWindowMove;
/** @brief 把指定边或角的交互缩放交给窗口管理器；不支持返回 false。 */
using core::window::beginWindowResize;

// Reports whether the created framebuffer actually carries alpha (GLFW honors
// the transparent request; SDL2 and compositor-less X11 do not).
/** @brief 查询实际 framebuffer 是否支持 alpha；请求透明并不保证后端支持。 */
using core::window::framebufferTransparent;

} // namespace eui::window
