#pragma once

#include <core/render/shadertoy.h>

#include "core/animation.h"
#include "core/layout.h"
#include "core/input/input_types.h"
#include "core/render/render_types.h"
#include "core/render/text_types.h"

namespace eui {

/** @copydoc core::Align */
using Align = core::Align;
/** @copydoc core::AnimProperty */
using AnimProperty = core::AnimProperty;
/** @copydoc core::Ease */
using Ease = core::Ease;
/** @copydoc core::Transition */
using Transition = core::Transition;
/** @copydoc core::Color */
using Color = core::Color;
/** @copydoc core::Vec2 */
using Vec2 = core::Vec2;
/** @copydoc core::Vec3 */
using Vec3 = core::Vec3;
/** @copydoc core::Rect */
using Rect = core::Rect;
/** @copydoc core::SizeValue */
using SizeValue = core::SizeValue;
/** @copydoc core::Gradient */
using Gradient = core::Gradient;
/** @copydoc core::GradientDirection */
using GradientDirection = core::GradientDirection;
/** @copydoc core::Border */
using Border = core::Border;
/** @copydoc core::Shadow */
using Shadow = core::Shadow;
/** @copydoc core::Transform */
using Transform = core::Transform;
/** @copydoc core::TransformMatrix */
using TransformMatrix = core::TransformMatrix;
/** @copydoc core::HorizontalAlign */
using HorizontalAlign = core::HorizontalAlign;
/** @copydoc core::VerticalAlign */
using VerticalAlign = core::VerticalAlign;
/** @copydoc core::overflow */
using overflow = core::overflow;
/** @copydoc core::TextStyle */
using TextStyle = core::TextStyle;
/** @copydoc core::CursorShape */
using CursorShape = core::CursorShape;
/** @copydoc core::InputKey */
using InputKey = core::InputKey;
/** @copydoc core::KeyAction */
using KeyAction = core::KeyAction;
/** @copydoc core::KeyModifiers */
using KeyModifiers = core::KeyModifiers;
/** @copydoc core::KeyEvent */
using KeyEvent = core::KeyEvent;
/** @copydoc core::TextInputEvent */
using TextInputEvent = core::TextInputEvent;
/** @copydoc core::PointerAction */
using PointerAction = core::PointerAction;
/** @copydoc core::PointerButton */
using PointerButton = core::PointerButton;
/** @copydoc core::PointerButtons */
using PointerButtons = core::PointerButtons;
/** @copydoc core::PointerEvent */
using PointerEvent = core::PointerEvent;
/** @copydoc core::GesturePhase */
using GesturePhase = core::GesturePhase;
/** @copydoc core::GestureEvent */
using GestureEvent = core::GestureEvent;
/** @copydoc core::FileDropEvent */
using FileDropEvent = core::FileDropEvent;
/** @copydoc core::render::ShaderToyChannel */
using ShaderToyChannel = core::render::ShaderToyChannel;
/** @copydoc core::render::ShaderToyChannelKind */
using ShaderToyChannelKind = core::render::ShaderToyChannelKind;
/** @copydoc core::render::ShaderToyError */
using ShaderToyError = core::render::ShaderToyError;
/** @copydoc core::render::ShaderToyErrorCode */
using ShaderToyErrorCode = core::render::ShaderToyErrorCode;
/** @copydoc core::render::ShaderToyGraph */
using ShaderToyGraph = core::render::ShaderToyGraph;
/** @copydoc core::render::ShaderToyPass */
using ShaderToyPass = core::render::ShaderToyPass;
/** @copydoc core::render::ShaderToySourceKind */
using ShaderToySourceKind = core::render::ShaderToySourceKind;
/** @copydoc core::render::ShaderToyUniform */
using ShaderToyUniform = core::render::ShaderToyUniform;
/** @copydoc core::render::ShaderToyUniformKind */
using ShaderToyUniformKind = core::render::ShaderToyUniformKind;
/** @brief 从 JSON 文件加载图定义；相对资源以文件目录解析。 */
using core::render::loadShaderToyGraphJson;
/** @brief 解析图定义 JSON，按 baseDirectory 解析相对资源路径，失败返回 false 并填充错误。 */
using core::render::parseShaderToyGraphJson;

/** @brief 按系数插值两种 RGBA 颜色。 */
inline Color mixColor(const Color& from, const Color& to, float amount) {
    return core::mixColor(from, to, amount);
}

} // namespace eui
