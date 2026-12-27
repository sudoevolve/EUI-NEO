#pragma once

#include "components/contextmenu.h"
#include "components/layout.h"
#include "core/render/text.h"

namespace components {

/** @brief 顶层菜单，子项复用 ContextMenuItem，支持级联菜单、禁用项、分隔线和动作。 */
struct MenuBarMenu {
    /** @brief UTF-8 显示文本。 */
    std::string text;
    /** @brief 按显示顺序排列的菜单项目。 */
    std::vector<ContextMenuItem> items;
};

/** @brief 客户区菜单栏；screen 使用 compose 的逻辑尺寸，默认放在窗口左上角。 */
class MenuBarBuilder : public ComponentLayout<MenuBarBuilder> {
public:
    /** @brief 借用 Ui 并保存稳定 id；构建器不拥有 Ui，二者仅在当前组合阶段使用。 */
    MenuBarBuilder(core::dsl::Ui& ui, std::string id) : ui_(ui), id_(std::move(id)) {}
    ~MenuBarBuilder() noexcept(false) { if (buildCheck_.automatic()) build(); }
    void cancel() { buildCheck_.start(); }
    /** @brief 提供屏幕逻辑宽高，用于把浮层约束在窗口内。 */
    MenuBarBuilder& screen(float w, float h) { screenWidth_ = std::max(0.0f, w); screenHeight_ = std::max(0.0f, h); return *this; }
    /** @brief 指定逻辑坐标；Stack 中覆盖自动对齐位置。 */
    MenuBarBuilder& position(float x, float y) { x_ = x; y_ = y; return *this; }
    /** @brief 指定相对父容器的横向逻辑坐标；流式布局仍由父容器定位。 */
    MenuBarBuilder& x(float value) { x_ = value; return *this; }
    /** @brief 指定相对父容器的纵向逻辑坐标；流式布局仍由父容器定位。 */
    MenuBarBuilder& y(float value) { y_ = value; return *this; }
    /** @brief 指定固定逻辑高度，不自动裁剪超出的绘制内容。 */
    MenuBarBuilder& height(float value) { height_ = std::max(1.0f, value); return *this; }
    /** @brief 指定下拉菜单面板的逻辑宽度。 */
    MenuBarBuilder& menuWidth(float value) { menuWidth_ = std::max(1.0f, value); return *this; }
    /** @brief 提供顶层菜单及其级联菜单项。 */
    MenuBarBuilder& menus(std::vector<MenuBarMenu> value) { menus_ = std::move(value); return *this; }
    /** @brief 由主题 token 更新组件视觉与尺寸参数；之后仍可逐项覆盖。 */
    MenuBarBuilder& theme(const theme::ThemeColorTokens& value) { tokens_ = value; return *this; }
    /** @brief 绑定菜单或选项被选择的回调。 */
    MenuBarBuilder& onSelect(std::function<void(int, const std::vector<int>&)> value) { onSelect_ = std::move(value); return *this; }
    /** @brief 把当前配置声明到 Ui；在本次 compose 中调用以生成组件节点。 */
    void build() {
        if (!buildCheck_.start()) return;
        ui_.markComponent(id_);
        auto& state = ui_.state<State>(id_ + ".menuState");
        if (state.open >= static_cast<int>(menus_.size())) state.open = -1;
        const float width = std::max(0.0f, screenWidth_ - x_);
        const float h = height_ > 0 ? height_ : tokens_.metrics.control.control;
        const int count = static_cast<int>(menus_.size());
        std::vector<bool> enabled;
        for (const auto& menu : menus_) enabled.push_back(!menu.items.empty());
        if (state.open >= 0 && !enabled[static_cast<std::size_t>(state.open)]) state.open = -1;
        const auto navigate = [&state, count, enabled](const core::KeyEvent& key) {
            if (!key.isDown() || count == 0) return false;
            if (key.key == core::InputKey::Escape) { state.open = -1; return true; }
            if (key.key != core::InputKey::Left && key.key != core::InputKey::Right) return false;
            for (int step = 0; step < count; ++step) {
                state.open = (state.open + (key.key == core::InputKey::Left ? count - 1 : 1)) % count;
                if (enabled[static_cast<std::size_t>(state.open)]) return true;
            }
            state.open = -1; return true;
        };
        auto root = ui_.stack(id_).position(x_, y_).size(width, h)
            .zIndex(state.open >= 0 ? layer::Menu : layer::Content).stackingContext();
        root = layoutRoot(root);
        root.content([&] {
            ui_.rect(id_ + ".bg").size(width, h).color(tokens_.surface).build();
            float x = 0;
            for (int i = 0; i < count; ++i) {
                const auto& menu = menus_[static_cast<std::size_t>(i)];
                const float w = std::min(std::max(0.0f, width - x),
                    core::TextPrimitive::measureTextWidth(menu.text, {}, tokens_.metrics.typography.body, 400) + tokens_.metrics.spacing.panel * 2);
                const auto header = id_ + ".header." + std::to_string(i);
                ui_.rect(header).x(x).size(w, h).accessible(core::AccessibleRole::Button, menu.text)
                    .accessibleExpanded(state.open == i).focusGroup(id_ + ".headers").activateOnFocus(false)
                    .disabled(menu.items.empty())
                    .states(state.open == i ? tokens_.surfaceActive : tokens_.surface, tokens_.surfaceHover, tokens_.surfaceActive)
                    .onClick([&state, i] { state.open = state.open == i ? -1 : i; })
                    .onHover([&state, i](bool hovered) { if (hovered && state.open >= 0) state.open = i; })
                    .onKeyEvent([&state, i, navigate](const core::KeyEvent& key) {
                        if (!key.isDown()) return false;
                        if (key.key == core::InputKey::Down || key.key == core::InputKey::Enter || key.key == core::InputKey::Space) {
                            state.open = i; return true;
                        }
                        return state.open >= 0 ? navigate(key) : false;
                    }).build();
                ui_.text(header + ".label").x(x).size(w, h).text(menu.text).fontSize(tokens_.metrics.typography.body)
                    .maxLines(1).overflow(core::overflow::Ellipsis)
                    .color(tokens_.text).horizontalAlign(core::HorizontalAlign::Center).verticalAlign(core::VerticalAlign::Center).build();
                {
                    contextMenu(ui_, id_ + ".popup." + std::to_string(i)).screen(width, std::max(0.0f, screenHeight_ - y_))
                        .position(x, h).size(menuWidth_, tokens_.metrics.control.segmented).items(menu.items)
                        .theme(tokens_).open(state.open == i).dismissExclusion({0, 0, width, h})
                        .onOpenChange([&state](bool open) { if (!open) state.open = -1; })
                        .onNavigate(navigate).onSelectPath([onSelect = onSelect_, i](const auto& path) { if (onSelect) onSelect(i, path); }).build();
                }
                x += w;
            }
        }).build();
    }
private:
    struct State { int open = -1; };
    core::dsl::Ui& ui_;
    std::string id_;
    core::dsl::detail::ComponentBuild buildCheck_ = ui_.componentBuild();
    std::vector<MenuBarMenu> menus_;
    theme::ThemeColorTokens tokens_ = theme::dark();
    std::function<void(int, const std::vector<int>&)> onSelect_;
    float x_ = 0, y_ = 0, screenWidth_ = 800, screenHeight_ = 600, height_ = 0, menuWidth_ = 220;
};

/** @brief 创建客户区菜单栏构建器；id 在页面作用域内需唯一且跨帧稳定。 */
inline MenuBarBuilder menuBar(core::dsl::Ui& ui, const std::string& id) { return MenuBarBuilder(ui, id); }

} // namespace components
