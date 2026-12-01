#pragma once

#include "core/render/render_types.h"
#include <string>

namespace core {

/** @brief 后端无关的控件语义；系统屏幕阅读器桥接可消费相同信息。 */
enum class AccessibleRole {
    None /**< 不启用该类型或标志。 */, Button /**< 按钮语义。 */, CheckBox /**< 复选框语义。 */, Radio /**< 单选框语义。 */, Switch /**< 开关语义。 */, Slider /**< 滑块语义。 */, TextInput /**< 文本输入语义。 */, ComboBox /**< 组合选择语义。 */,
    ListItem /**< 列表项语义。 */, Tab /**< 标签页语义。 */, Dialog /**< 对话框语义。 */, Table /**< 表格语义。 */, ColumnHeader /**< 表头语义。 */, Cell /**< 单元格语义。 */
};

/** @brief 当前 UI 的语义快照，不持有组件或回调引用。bounds 为布局逻辑坐标，未叠加动画与滚动变换。 */
struct AccessibleNode {
    /** @brief 作用域内稳定的标识，不应随帧改变。 */
    std::string id;
    /** @brief 语义父节点 id。 */
    std::string parentId;
    /** @brief 语义角色。 */
    AccessibleRole role = AccessibleRole::None;
    /** @brief 用于查找或绑定的稳定名称。 */
    std::string name;
    /** @brief 提供给辅助技术的当前值文本。 */
    std::string value;
    /** @brief 当前区域边界。 */
    Rect bounds;
    /** @brief 语义是否勾选。 */
    bool checked = false;
    /** @brief 语义展开状态。 */
    bool expanded = false;
    /** @brief 禁用状态标记。 */
    bool disabled = false;
    /** @brief 当前是否拥有焦点。 */
    bool focused = false;
    /** @brief 语义是否选中。 */
    bool selected = false;
};

} // namespace core
