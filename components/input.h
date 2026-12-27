#pragma once

#include "components/layout.h"

#include "components/theme.h"
#include "components/input_model.h"
#include "components/scroll.h"
#include "core/dsl.h"
#include "eui/signal.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <utility>

namespace components {

/** @brief 文本输入框的颜色、尺寸及效果参数；使用 style 应用到组件。 */
struct InputStyle {
    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    InputStyle() : InputStyle(theme::dark()) {}

    /** @brief 初始化组件样式；传入主题时从对应 token 推导视觉参数。 */
    explicit InputStyle(const theme::ThemeColorTokens& tokens) {
        background = tokens.surface;
        focused = theme::resolveFieldFill(tokens, tokens.surface, 0.20f, 0.70f);
        border = theme::withOpacity(tokens.border, 0.78f);
        focusBorder = theme::withAlpha(tokens.primary, 0.86f);
        text = tokens.text;
        placeholder = theme::withOpacity(tokens.text, 0.45f);
        cursor = tokens.primary;
        shadow = theme::popupShadow(tokens);
        radius = tokens.metrics.radius.popup;
    }

    /** @brief 背景填充色。 */
    core::Color background;
    /** @brief 聚焦背景色，RGBA 分量使用 0..1。 */
    core::Color focused;
    /** @brief 边框样式或颜色。 */
    core::Color border;
    /** @brief 键盘聚焦时的边框色。 */
    core::Color focusBorder;
    /** @brief 文字颜色，RGBA 分量使用 0..1。 */
    core::Color text;
    /** @brief 空内容提示色。 */
    core::Color placeholder;
    /** @brief 文本光标颜色，RGBA 分量使用 0..1。 */
    core::Color cursor;
    /** @brief 外阴影参数。 */
    core::Shadow shadow;
    /** @brief 圆角逻辑半径。 */
    float radius = 10.0f;
};

/** @brief 文本输入框声明构建器；借用 Ui，build 将配置转换为本次界面节点。 */
class InputBuilder : public ComponentLayout<InputBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    InputBuilder(core::dsl::Ui& ui, std::string id)
        : ui_(ui), id_(std::move(id)) {}
    ~InputBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }

    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    InputBuilder& x(float value) { x_ = value; hasX_ = true; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    InputBuilder& y(float value) { y_ = value; hasY_ = true; return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    InputBuilder& position(float xValue, float yValue) { return x(xValue).y(yValue); }
    /** @brief 指定宽高；UI 几何尺寸使用逻辑单位。 */
    InputBuilder& size(float width, float height) { width_ = width; height_ = height; return *this; }
    /** @brief 设置输入框的受控 UTF-8 业务值；输入后通过 onChange 写回页面。 */
    InputBuilder& value(std::string value) { text_ = std::move(value); return *this; }
    /** @brief 读取 Signal 当前值并绑定变化写回；Signal 必须比控件回调活得更久。 */
    InputBuilder& bind(eui::Signal<std::string>& signal) {
        value(signal.get());
        onChange_.bind([&signal](const std::string& value) { signal.set(value); });
        return *this;
    }
    /** @brief 设置内容为空或尚未选择时显示的提示文本。 */
    InputBuilder& placeholder(std::string value) { placeholder_ = std::move(value); return *this; }
    /** @brief 设置面向辅助技术的控件名称，避免仅依赖图标或占位符。 */
    InputBuilder& accessibleName(std::string value) { accessibleName_ = std::move(value); return *this; }
    /** @brief 启用多行输入；密码模式仍强制单行。 */
    InputBuilder& multiline(bool value = true) { multiline_ = value; return *this; }
    /** @brief 以掩码显示输入内容；密码模式始终使用单行布局，业务值仍保持原文。 */
    InputBuilder& password(bool value = true) { password_ = value; return *this; }
    /** @brief 撤销和重做历史的合计字节预算，0 关闭历史；默认 8 MiB。 */
    InputBuilder& undoByteBudget(std::size_t value) { undoByteBudget_ = value; return *this; }
    /** @brief 多行输入溢出时显示垂直滚动条，默认关闭；不影响滚轮和光标跟随。 */
    InputBuilder& scrollbar(bool value = true) { scrollbar_ = value; return *this; }
    /** @brief 设置逻辑字号；最终渲染由 Runtime 应用 DPI 与 UI 缩放。 */
    InputBuilder& fontSize(float value) { fontSize_ = std::max(1.0f, value); return *this; }
    /** @brief 设置字体族或字体文件；无法加载时按字体栈回退。 */
    InputBuilder& fontFamily(std::string value) { fontFamily_ = std::move(value); return *this; }
    /** @brief 设置内容与边缘的逻辑内缩距离。 */
    InputBuilder& inset(float value) { inset_ = std::max(0.0f, value); return *this; }
    /** @brief 应用组件的样式值；不转移业务状态所有权。 */
    InputBuilder& style(const InputStyle& value) { style_ = value; return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    InputBuilder& theme(const theme::ThemeColorTokens& tokens) {
        style_ = InputStyle(tokens);
        scrollStyle_ = ScrollStyle(tokens);
        metrics_ = tokens.metrics;
        return *this;
    }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    InputBuilder& transition(const core::Transition& value) { transition_ = value; return *this; }
    /** @brief 配置状态变化的过渡；duration 使用秒。 */
    InputBuilder& transition(float duration, core::Ease ease = core::Ease::OutCubic) {
        transition_ = core::Transition::make(duration, ease);
        return *this;
    }
    /** @brief 绑定控件业务值变化通知；受控用法需在回调中更新页面状态。 */
    InputBuilder& onChange(std::function<void(const std::string&)> callback) {
        onChange_.observe(std::move(callback));
        return *this;
    }
    /** @brief 绑定输入确认回调。 */
    InputBuilder& onEnter(std::function<void()> callback) {
        onEnter_ = std::move(callback);
        return *this;
    }
    /** @brief 绑定输入控件的焦点变化通知。 */
    InputBuilder& onFocus(std::function<void(bool)> callback) {
        onFocus_ = std::move(callback);
        return *this;
    }

    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        const std::string hitId = id_ + ".hit";
        const bool focused = ui_.isFocused(hitId);
        const float inset = inset_ >= 0.0f ? inset_ : metrics_.spacing.content;
        const float fontSize = fontSize_ > 0.0f ? fontSize_ : metrics_.typography.input;
        // 开启时固定预留槽位，避免溢出临界点因滚动条显隐反复改变换行宽度。
        const bool allowMultiline = multiline_ && !password_;
        const float passwordToggleWidth = password_ ? std::max(28.0f, fontSize * 1.8f) : 0.0f;
        const float scrollbarWidth = scrollbar_ && allowMultiline
            ? std::min(metrics_.control.scrollbar, std::max(0.0f, width_ - inset * 2.0f)) : 0.0f;
        const float scrollbarGutter = scrollbarWidth > 0.0f ? scrollbarWidth + 4.0f : 0.0f;
        const float textWidth = std::max(0.0f, width_ - inset * 2.0f - scrollbarGutter - passwordToggleWidth);
        const std::function<void(const std::string&)> onChange = onChange_.callback();
        const std::function<void()> onEnter = onEnter_;
        const std::function<void(bool)> onFocus = onFocus_;
        const float textLineHeight = fontSize * 1.2f;
        const float textY = allowMultiline ? inset : std::max(0.0f, (height_ - textLineHeight) * 0.5f);
        const float textHeight = allowMultiline ? std::max(0.0f, height_ - inset * 2.0f) : textLineHeight;
        const float width = width_ - scrollbarGutter - passwordToggleWidth;
        const float controlWidth = width;
        const std::string fontFamily = fontFamily_;
        InputState& state = ui_.state<InputState>(id_);
        state.undoByteBudget = undoByteBudget_;
        InputModel::trimHistory(state);
        if (state.text != text_) {
            const bool wasFocused = focused;
            state.text = text_;
            ++state.textRevision;
            state.cursor = InputModel::clampUtf8Boundary(state.text, static_cast<int>(state.text.size()));
            state.selectionStart = state.cursor;
            state.selectionEnd = state.cursor;
            if (!wasFocused) {
                state.horizontalScroll = 0.0f;
                state.verticalScroll = 0.0f;
                state.undoStack.clear();
                state.redoStack.clear();
            }
        }
        state.cursor = InputModel::clampUtf8Boundary(state.text, state.cursor);
        state.selectionStart = InputModel::clampUtf8Boundary(state.text, state.selectionStart);
        state.selectionEnd = InputModel::clampUtf8Boundary(state.text, state.selectionEnd);
        const bool hasComposition = focused && !state.compositionText.empty();
        InputState& sourceDisplay = InputModel::displayState(state, hasComposition);
        const bool maskPassword = password_ && !state.passwordVisible;
        InputState& display = maskPassword ? InputModel::maskedDisplayState(sourceDisplay) : sourceDisplay;
        const InputLayout layout = InputLayout::build(display, textWidth, textHeight, controlWidth, inset, textY, textLineHeight, fontFamily_, fontSize, allowMultiline);
        state.horizontalScroll = display.horizontalScroll;
        state.verticalScroll = display.verticalScroll;
        const bool empty = display.text.empty();
        const bool hasSelection = !layout.selectionRects.empty();
        const std::string textDirtyKey = id_ + ".text|" + std::to_string(state.textRevision) + "|" + std::to_string(display.textRevision) +
            "|" + std::to_string(static_cast<int>(std::lround(state.horizontalScroll * 64.0f))) +
            "|" + std::to_string(static_cast<int>(std::lround(state.verticalScroll * 64.0f))) +
            (empty ? "|p" : "|v") + (hasComposition ? "|ime" : "") + (maskPassword ? "|password" : "|text");
        const float renderedTextHeight = allowMultiline ? layout.contentHeight : textHeight;
        const float caretX = layout.clampedCursorX();
        const bool password = password_;
        const auto compositionRange = InputModel::selectionRange(state);
        const int compositionSize = hasComposition ? static_cast<int>(state.compositionText.size()) : 0;
        const auto documentIndex = [password, &display, hasComposition, compositionRange, compositionSize](int index) {
            if (password) index = InputModel::sourceIndexForDisplay(display, index);
            if (!hasComposition || index <= compositionRange.first) return index;
            if (index < compositionRange.first + compositionSize) return compositionRange.first;
            return index - compositionSize + compositionRange.second - compositionRange.first;
        };

        auto root = layoutRoot(ui_.stack(id_))
            .size(width_, height_)
            .clip()
            .dirtyKey(InputModel::makeDirtyKey(state, focused, layout) + (scrollbar_ ? "|bar" : "|no-bar"));
        if (hasX_) {
            root.x(x_);
        }
        if (hasY_) {
            root.y(y_);
        }
        root.content([&] {
                auto hit = ui_.rect(hitId)
                    .accessible(core::AccessibleRole::TextInput, accessibleName_.empty() ? placeholder_ : accessibleName_, password_ ? std::string{} : state.text)
                    .size(width_, height_)
                    .color(style_.background)
                    .radius(style_.radius)
                    .border(1.0f, focused ? style_.focusBorder : style_.border)
                    .shadow(focused ? style_.shadow : core::Shadow{})
                    .transition(transition_)
                    .focusable()
                    .imeRect(caretX, layout.cursorY, 1.5f, textLineHeight)
                    .onPress([&state, controlWidth, inset, layout, documentIndex](const core::PointerEvent& event, const core::Rect& bounds) {
                        state.lastBounds = bounds;
                        state.cursor = InputModel::clampUtf8Boundary(state.text, documentIndex(layout.cursorFromPointer(event.x, event.y, bounds, controlWidth, inset)));
                        state.hasPreferredCursorX = false;
                        InputModel::clearSelection(state);
                        state.dragAnchor = state.cursor;
                        state.selecting = true;
                    })
                    .onFocusChanged(onFocus)
                    .onDrag([&state, width, controlWidth, inset, fontSize, fontFamily, allowMultiline, textHeight, layout, documentIndex](const core::dsl::DragEvent& event) {
                        state.cursor = InputModel::clampUtf8Boundary(state.text, documentIndex(layout.cursorFromPointer(event.x, event.y, state.lastBounds, controlWidth, inset)));
                        state.hasPreferredCursorX = false;
                        state.selectionStart = state.dragAnchor;
                        state.selectionEnd = state.cursor;
                        if (allowMultiline) {
                            InputModel::syncVerticalScroll(state, layout, textHeight);
                        } else {
                            InputModel::syncScroll(state, std::max(0.0f, width - inset * 2.0f), fontFamily, fontSize);
                        }
                    });
                if (allowMultiline && layout.maxVerticalScroll > 0.0f) {
                    hit.onScroll([&state, layout, fontSize](const core::ScrollEvent& event) {
                        const float step = std::max(12.0f, fontSize * 2.2f);
                        state.followCaret = false;
                        state.verticalScroll = std::clamp(
                            state.verticalScroll - static_cast<float>(event.y) * step,
                            0.0f,
                            layout.maxVerticalScroll);
                    });
                }
                hit.onKeyEvent([&state, allowMultiline, password, onChange, onEnter, width, inset, fontSize, fontFamily, textHeight](const core::KeyEvent& event) {
                        if (!event.isDown()) {
                            return false;
                        }

                        state.followCaret = true;
                        bool changed = false;
                        bool handled = true;
                        const bool shortcut = event.modifiers.shortcut();
                        if (!state.compositionText.empty() &&
                            (event.key == core::InputKey::Backspace ||
                             event.key == core::InputKey::Delete)) {
                            return true;
                        }
                        const bool undo = shortcut && !event.modifiers.shift && event.key == core::InputKey::Z;
                        const bool redo = shortcut &&
                            (event.key == core::InputKey::Y ||
                             (event.modifiers.shift && event.key == core::InputKey::Z));
                        if (undo || redo) {
                            if (!state.compositionText.empty()) {
                                state.compositionText.clear();
                                ++state.compositionRevision;
                            }
                            changed = undo ? InputModel::undoEdit(state) : InputModel::redoEdit(state);
                            if (allowMultiline) {
                                state.horizontalScroll = 0.0f;
                                const InputLayout nextLayout = InputLayout::build(
                                    state,
                                    std::max(0.0f, width - inset * 2.0f),
                                    textHeight,
                                    width,
                                    inset,
                                    0.0f,
                                    fontSize * 1.2f,
                                    fontFamily,
                                    fontSize,
                                    allowMultiline);
                                InputModel::syncVerticalScroll(state, nextLayout, textHeight);
                            } else {
                                InputModel::syncScroll(state, std::max(0.0f, width - inset * 2.0f), fontFamily, fontSize);
                            }
                            if (changed && onChange) {
                                onChange(state.text);
                            }
                            return true;
                        }

                        if (shortcut && event.key == core::InputKey::A) {
                            state.selectionStart = 0;
                            state.selectionEnd = static_cast<int>(state.text.size());
                            state.cursor = state.selectionEnd;
                        } else if (shortcut && event.key == core::InputKey::C) {
                            if (!password) InputModel::copySelection(state);
                        } else if (shortcut && event.key == core::InputKey::X) {
                            if (!password && InputModel::hasTextSelection(state)) {
                                InputModel::copySelection(state);
                                InputModel::pushUndoState(state);
                                InputModel::eraseSelection(state);
                                changed = true;
                            }
                        } else if (shortcut && event.key == core::InputKey::V) {
                            // Clipboard text is delivered separately through onTextInput.
                        } else if (event.key == core::InputKey::Left) {
                            InputModel::moveCursor(state, -1, event.modifiers.shift, fontFamily, fontSize, allowMultiline, std::max(0.0f, width - inset * 2.0f));
                        } else if (event.key == core::InputKey::Right) {
                            InputModel::moveCursor(state, 1, event.modifiers.shift, fontFamily, fontSize, allowMultiline, std::max(0.0f, width - inset * 2.0f));
                        } else if (event.key == core::InputKey::Up && allowMultiline) {
                            InputModel::moveCursorVertical(state, -1, event.modifiers.shift, fontFamily, fontSize, std::max(0.0f, width - inset * 2.0f), textHeight);
                        } else if (event.key == core::InputKey::Down && allowMultiline) {
                            InputModel::moveCursorVertical(state, 1, event.modifiers.shift, fontFamily, fontSize, std::max(0.0f, width - inset * 2.0f), textHeight);
                        } else if (event.key == core::InputKey::Home) {
                            if (allowMultiline) {
                                InputModel::moveCursorToLineEdge(state, false, event.modifiers.shift, fontFamily, fontSize, std::max(0.0f, width - inset * 2.0f));
                            } else {
                                InputModel::moveCursorTo(state, 0, event.modifiers.shift);
                            }
                        } else if (event.key == core::InputKey::End) {
                            if (allowMultiline) {
                                InputModel::moveCursorToLineEdge(state, true, event.modifiers.shift, fontFamily, fontSize, std::max(0.0f, width - inset * 2.0f));
                            } else {
                                InputModel::moveCursorTo(state, static_cast<int>(state.text.size()), event.modifiers.shift);
                            }
                        } else if (event.key == core::InputKey::Delete) {
                            if (InputModel::hasTextSelection(state)) {
                                InputModel::pushUndoState(state);
                                InputModel::eraseSelection(state);
                                changed = true;
                            } else if (state.cursor < static_cast<int>(state.text.size())) {
                                const int next = InputModel::nextCursorIndex(state, fontFamily, fontSize, allowMultiline, std::max(0.0f, width - inset * 2.0f));
                                InputModel::pushUndoState(state);
                                state.text.erase(static_cast<std::size_t>(state.cursor), static_cast<std::size_t>(next - state.cursor));
                                ++state.textRevision;
                                changed = true;
                            }
                        } else if (event.key == core::InputKey::Backspace) {
                            if (InputModel::hasTextSelection(state)) {
                                InputModel::pushUndoState(state);
                                InputModel::eraseSelection(state);
                                changed = true;
                            } else if (state.cursor > 0) {
                                const int previous = InputModel::prevCursorIndex(state, fontFamily, fontSize, allowMultiline, std::max(0.0f, width - inset * 2.0f));
                                InputModel::pushUndoState(state);
                                state.text.erase(static_cast<std::size_t>(previous), static_cast<std::size_t>(state.cursor - previous));
                                ++state.textRevision;
                                state.cursor = previous;
                                InputModel::clearSelection(state);
                                changed = true;
                            }
                        } else if (event.key == core::InputKey::Enter) {
                            if (allowMultiline) {
                                InputModel::pushUndoState(state);
                                InputModel::insertAtCursor(state, "\n");
                                changed = true;
                            } else if (onEnter) {
                                onEnter();
                            }
                        } else if (event.key == core::InputKey::Escape) {
                            if (onEnter) {
                                onEnter();
                            }
                        } else {
                            handled = false;
                        }
                        if (allowMultiline) {
                            state.horizontalScroll = 0.0f;
                        } else {
                            InputModel::syncScroll(state, std::max(0.0f, width - inset * 2.0f), fontFamily, fontSize);
                        }
                        if (changed && onChange) {
                            onChange(state.text);
                        }
                        return handled;
                    })
                    .onTextInput([&state, allowMultiline, onChange, width, inset, fontSize, fontFamily](const core::TextInputEvent& event) {
                        state.followCaret = true;
                        bool changed = false;
                        const std::string nextComposition = event.composing
                            ? InputModel::filteredText(event.compositionText, allowMultiline)
                            : std::string{};
                        if (state.compositionText != nextComposition) {
                            state.compositionText = nextComposition;
                            ++state.compositionRevision;
                        }

                        const auto insertText = [&](const std::string& text) {
                            if (text.empty()) {
                                return;
                            }
                            if (!state.compositionText.empty()) {
                                state.compositionText.clear();
                                ++state.compositionRevision;
                            }
                            InputModel::pushUndoState(state);
                            InputModel::insertAtCursor(state, InputModel::filteredText(text, allowMultiline));
                            changed = true;
                        };
                        insertText(event.text);
                        insertText(event.pasteText);

                        if (allowMultiline) {
                            state.horizontalScroll = 0.0f;
                        } else {
                            InputModel::syncScroll(state, std::max(0.0f, width - inset * 2.0f), fontFamily, fontSize);
                        }
                        if (changed && onChange) {
                            onChange(state.text);
                        }
                    })
                    .build();

                ui_.stack(id_ + ".textViewport")
                    .position(inset, textY)
                    .size(textWidth, textHeight)
                    .clip()
                    .content([&] {
                        if (hasSelection) {
                            for (size_t index = 0; index < layout.selectionRects.size(); ++index) {
                                const auto& selectionRect = layout.selectionRects[index];
                                ui_.rect(id_ + ".selection." + std::to_string(index))
                                    .position(selectionRect.x - inset, selectionRect.y - textY)
                                    .size(selectionRect.width, selectionRect.height)
                                    .color(theme::withAlpha(style_.cursor, hasComposition ? 0.12f : 0.24f))
                                    .radius(allowMultiline ? 0.0f : 3.0f)
                                    .build();
                                if (hasComposition) {
                                    ui_.rect(id_ + ".composition.underline." + std::to_string(index))
                                        .position(selectionRect.x - inset, selectionRect.y - textY + textLineHeight - 2.f)
                                        .size(selectionRect.width, 1.f).color(style_.cursor).build();
                                }
                            }
                        }

                        if (allowMultiline && !empty) {
                            const auto& lines = layout.lineList();
                            const auto firstLine = static_cast<std::size_t>(std::max(0.0f, std::floor(state.verticalScroll / textLineHeight)));
                            const auto endLine = std::min(lines.size(), static_cast<std::size_t>(std::ceil((state.verticalScroll + textHeight) / textLineHeight)) + 1);
                            for (std::size_t index = firstLine; index < endLine; ++index) {
                                const auto& line = lines[index];
                                const float y = static_cast<float>(index) * textLineHeight - state.verticalScroll;
                                if (y + textLineHeight < 0.0f || y > textHeight) {
                                    continue;
                                }
                                ui_.text(id_ + ".text." + std::to_string(index))
                                    .position(0.0f, y)
                                    .size(layout.visibleTextWidth, textLineHeight)
                                    .dirtyKey(textDirtyKey + "|" + std::to_string(index))
                                    .text(display.text.substr(static_cast<std::size_t>(line.start),
                                                            static_cast<std::size_t>(std::max(0, line.end - line.start))))
                                    .fontSize(fontSize)
                                    .fontFamily(fontFamily_)
                                    .lineHeight(textLineHeight)
                                    .color(style_.text)
                                    .wrap(false)
                                    .verticalAlign(core::VerticalAlign::Top)
                                    .build();
                            }
                        } else {
                            ui_.text(id_ + ".text")
                                .position(-state.horizontalScroll, -state.verticalScroll)
                                .size(layout.visibleTextWidth, renderedTextHeight)
                                .dirtyKey(textDirtyKey)
                                .text(empty ? placeholder_ : display.text)
                                .fontSize(fontSize)
                                .fontFamily(fontFamily_)
                                .lineHeight(textLineHeight)
                                .color(empty ? style_.placeholder : style_.text)
                                .wrap(false)
                                .verticalAlign(core::VerticalAlign::Center)
                                .build();
                        }

                        if (focused) {
                            ui_.rect(id_ + ".cursor")
                                .position(caretX - inset, layout.cursorY - textY)
                                .size(1.5f, fontSize * 1.18f)
                                .color(style_.cursor)
                                .radius(1.0f)
                                .build();
                        }
                    })
                    .build();

                if (password_) {
                    ui_.text(id_ + ".passwordToggle")
                        .position(width_ - inset - passwordToggleWidth, 0.0f)
                        .size(passwordToggleWidth, height_)
                        .icon(state.passwordVisible ? 0xF070 : 0xF06E)
                        .fontSize(std::max(12.0f, fontSize * 0.82f))
                        .color(style_.placeholder)
                        .horizontalAlign(core::HorizontalAlign::Center)
                        .verticalAlign(core::VerticalAlign::Center)
                        .accessible(core::AccessibleRole::Button,
                                    state.passwordVisible ? "Hide password" : "Show password")
                        .preserveFocusOnPress()
                        .onClick([&state] { state.passwordVisible = !state.passwordVisible; })
                        .build();
                }
                if (scrollbarWidth > 0.0f && textHeight > 0.0f && layout.maxVerticalScroll > 0.0f) {
                    const float thumbHeight = std::clamp(textHeight * textHeight / layout.contentHeight,
                                                        std::min(24.0f, textHeight), textHeight);
                    const float travel = textHeight - thumbHeight;
                    const float maximum = layout.maxVerticalScroll;
                    const float thumbY = travel * state.verticalScroll / maximum;
                    const float barX = width_ - inset - scrollbarWidth;
                    const auto wheel = [&state, maximum, fontSize](const core::ScrollEvent& event) {
                        state.followCaret = false;
                        state.verticalScroll = std::clamp(state.verticalScroll - static_cast<float>(event.y) *
                            std::max(12.0f, fontSize * 2.2f), 0.0f, maximum);
                    };
                    ui_.rect(id_ + ".scrollbar.track")
                        .position(barX, textY).size(scrollbarWidth, textHeight)
                        .color(scrollStyle_.track).radius(scrollStyle_.radius)
                        .preserveFocusOnPress().onScroll(wheel)
                        .onPress([&state, maximum, travel, thumbHeight, textHeight](const core::PointerEvent& event, const core::Rect& bounds) {
                            const float scale = bounds.height / textHeight;
                            const float y = static_cast<float>(event.y - bounds.y) / std::max(0.001f, scale);
                            state.followCaret = false;
                            state.verticalScroll = travel > 0.0f ? std::clamp((y - thumbHeight * 0.5f) / travel, 0.0f, 1.0f) * maximum : 0.0f;
                        }).build();
                    ui_.rect(id_ + ".scrollbar.thumb")
                        .position(barX, textY + thumbY).size(scrollbarWidth, thumbHeight)
                        .states(scrollStyle_.thumb, scrollStyle_.thumbHover, scrollStyle_.thumbPressed)
                        .radius(scrollStyle_.radius).cursor(core::CursorShape::Hand)
                        .preserveFocusOnPress().onScroll(wheel)
                        .onPress([&state, thumbHeight](const core::PointerEvent&, const core::Rect& bounds) {
                            state.followCaret = false;
                            state.scrollbarDragOffset = state.verticalScroll;
                            state.scrollbarDragScale = std::max(0.001f, bounds.height / thumbHeight);
                        })
                        .onDrag([&state, travel, maximum](const core::dsl::DragEvent& event) {
                            state.followCaret = false;
                            if (travel > 0.0f) {
                                state.verticalScroll = std::clamp(state.scrollbarDragOffset +
                                    static_cast<float>(event.totalY) / state.scrollbarDragScale * maximum / travel, 0.0f, maximum);
                            }
                        }).build();
                }
            })
            .build();
    }

private:
    using InputModel = input_detail::InputModel;
    using InputState = InputModel::InputState;
    using InputLayout = InputModel::InputLayout;

    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    std::string accessibleName_;
    std::size_t undoByteBudget_ = 8u * 1024u * 1024u;
    InputStyle style_;
    ScrollStyle scrollStyle_;
    theme::ThemeMetricTokens metrics_;
    core::Transition transition_ = core::Transition::make(0.16f, core::Ease::OutCubic);
    eui::detail::BoundCallback<const std::string&> onChange_;
    std::function<void()> onEnter_;
    std::function<void(bool)> onFocus_;
    std::string text_;
    std::string placeholder_ = "Hello EUI-NEO 😉";
    bool multiline_ = false;
    bool password_ = false;
    bool scrollbar_ = false;
    float width_ = 260.0f;
    float height_ = 44.0f;
    float x_ = 0.0f;
    float y_ = 0.0f;
    float inset_ = -1.0f;
    float fontSize_ = 0.0f;
    std::string fontFamily_ = "Microsoft YaHei";
    bool hasX_ = false;
    bool hasY_ = false;
};

/** @brief 创建文本输入框构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline InputBuilder input(core::dsl::Ui& ui, const std::string& id) {
    return InputBuilder(ui, id);
}

} // namespace components
