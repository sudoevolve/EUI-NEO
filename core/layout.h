#pragma once

#include <algorithm>
#include <functional>
#include <limits>
#include <memory>
#include <vector>

namespace core {

/** @brief 布局主轴或交叉轴对齐策略。 */
enum class Align {
    START /**< 靠近主轴或交叉轴起点。 */,
    CENTER /**< 在可用轴向空间内居中。 */,
    END /**< 靠近主轴或交叉轴终点。 */
};

/** @brief 子节点的排列与叠放策略。 */
enum class LayoutType {
    Row /**< 子节点横向排列。 */,
    Column /**< 子节点纵向排列。 */,
    Stack /**< 子节点叠放。 */,
    Flow /**< 子节点流式排列并换行。 */
};

/** @brief 固定尺寸、内容包裹与父布局填充策略。 */
enum class SizeMode {
    Fixed /**< 使用指定固定尺寸。 */,
    WrapContent /**< 由内容测量尺寸。 */,
    Fill /**< 使用父布局分配的剩余空间。 */
};

/** @brief 尺寸模式与数值；固定值、包裹内容和填充由父布局统一解释。 */
struct SizeValue {
    /** @brief 固定尺寸、按内容测量或填充父布局的尺寸策略。 */
    SizeMode mode = SizeMode::Fixed;
    /** @brief Fixed 模式的逻辑尺寸；其他模式不使用此值。 */
    float value = 0.0f;

    /** @brief 构造固定逻辑尺寸。 */
    static SizeValue fixed(float value) {
        return {SizeMode::Fixed, value};
    }

    /** @brief 构造按内容测量单个尺寸的策略。 */
    static SizeValue wrapContent() {
        return {SizeMode::WrapContent, 0.0f};
    }

    /** @brief 构造填充父布局分配空间的尺寸策略。 */
    static SizeValue fill() {
        return {SizeMode::Fill, 0.0f};
    }
};

/** @brief 四边逻辑距离；字段顺序为左、上、右、下。 */
struct EdgeInsets {
    /** @brief 左侧逻辑距离。 */
    float left = 0.0f;
    /** @brief 上侧逻辑距离。 */
    float top = 0.0f;
    /** @brief 右侧逻辑距离。 */
    float right = 0.0f;
    /** @brief 下侧逻辑距离。 */
    float bottom = 0.0f;

    /** @brief 用同一逻辑距离填充四边。 */
    static EdgeInsets all(float value) {
        return {value, value, value, value};
    }
};

/** @brief 布局结果矩形，使用左上原点的逻辑坐标。 */
struct LayoutRect {
    /** @brief 相对父布局的逻辑横坐标。 */
    float x = 0.0f;
    /** @brief 相对父布局的逻辑纵坐标。 */
    float y = 0.0f;
    /** @brief 逻辑宽度。 */
    float width = 0.0f;
    /** @brief 逻辑高度。 */
    float height = 0.0f;
};

/** @brief 无渲染依赖的布局节点，拥有子节点；先 measure 再 layout 得到最终逻辑坐标。 */
class Node {
public:
    /** @brief 无渲染依赖的布局节点，拥有子节点；先 measure 再 layout 得到最终逻辑坐标。 */
    explicit Node(LayoutType type = LayoutType::Stack)
        : type_(type) {}

    /** @brief 把子布局节点交由父节点拥有，返回借用指针。 */
    Node* addChild(std::unique_ptr<Node> child) {
        children_.push_back(std::move(child));
        return children_.back().get();
    }

    /** @brief 把子布局节点交由父节点拥有，返回借用指针。 */
    Node* addChild(LayoutType type = LayoutType::Stack) {
        children_.push_back(std::make_unique<Node>(type));
        return children_.back().get();
    }

    /** @brief 指定节点的 Row、Column、Stack 或 Flow 布局类型。 */
    void setType(LayoutType type) { type_ = type; }
    /** @brief 指定宽度；数值使用逻辑单位，SizeValue 可选择固定、包裹或填充。 */
    void setWidth(SizeValue width) { width_ = width; }
    /** @brief 指定高度；数值使用逻辑单位，SizeValue 可选择固定、包裹或填充。 */
    void setHeight(SizeValue height) { height_ = height; }
    /** @brief 同时指定固定逻辑宽高。 */
    void setFixedSize(float width, float height) {
        width_ = SizeValue::fixed(width);
        height_ = SizeValue::fixed(height);
    }
    /** @brief 设置叶节点内容的固有逻辑尺寸。 */
    void setIntrinsicSize(float width, float height) {
        intrinsicWidth_ = std::max(0.0f, width);
        intrinsicHeight_ = std::max(0.0f, height);
    }
    /** @brief 叶节点按父布局分配的内容区域测量；回调不得修改布局树。 */
    void setMeasureFunction(std::function<LayoutRect(float, float)> measure) {
        measureFunction_ = std::move(measure);
    }
    /** @brief 设置参与父布局计算的外边距，顺序为左、上、右、下。 */
    void setMargin(const EdgeInsets& margin) { margin_ = margin; }
    /** @brief 设置容器内容内边距，顺序为左、上、右、下。 */
    void setPadding(const EdgeInsets& padding) { padding_ = padding; }
    /** @brief 设置主轴上相邻子项的逻辑间距。 */
    void setSpacing(float spacing) { spacing_ = spacing; }
    /** @brief 设置 Flow 布局的逻辑行间距。 */
    void setLineSpacing(float spacing) { lineSpacing_ = spacing; }
    /** @brief 设置主轴对齐；Row 横向，Column 纵向。 */
    void setMainAlign(Align align) { mainAlign_ = align; }
    /** @brief 设置交叉轴对齐；Row 纵向，Column 横向。 */
    void setCrossAlign(Align align) { crossAlign_ = align; }
    /** @brief 设置布局最小逻辑宽度。 */
    void setMinWidth(float value) { minWidth_ = std::max(0.0f, value); }
    /** @brief 设置布局最小逻辑高度。 */
    void setMinHeight(float value) { minHeight_ = std::max(0.0f, value); }
    /** @brief 设置布局最大逻辑宽度；非正值表示不限制。 */
    void setMaxWidth(float value) { maxWidth_ = value > 0.0f ? value : std::numeric_limits<float>::max(); }
    /** @brief 设置布局最大逻辑高度；非正值表示不设上限。 */
    void setMaxHeight(float value) { maxHeight_ = value > 0.0f ? value : std::numeric_limits<float>::max(); }
    /** @brief 按权重分配父 Row/Column 主轴上的剩余空间。 */
    void setFlexGrow(float value) { flexGrow_ = std::max(0.0f, value); }
    /** @brief 按权重收缩父布局主轴空间；0 不参与收缩。 */
    void setFlexShrink(float value) { flexShrink_ = std::max(0.0f, value); }
    /** @brief 脱离父容器的流式测量；适合叠放背景和弹层。 */
    void setIgnoreLayout(bool value) { ignoreLayout_ = value; }
    /** @brief 设置相对父布局的逻辑位置；hasX、hasY 分别决定对应轴是否使用显式定位。 */
    void setPosition(float x, float y, bool hasX, bool hasY) {
        x_ = x;
        y_ = y;
        hasX_ = hasX;
        hasY_ = hasY;
    }

    /** @brief 查询当前对象类型。 */
    LayoutType type() const { return type_; }
    /** @brief 读取宽度尺寸模式与固定值。 */
    const SizeValue& widthValue() const { return width_; }
    /** @brief 读取高度尺寸模式与固定值。 */
    const SizeValue& heightValue() const { return height_; }
    /** @brief 借用参与父布局计算的外边距，顺序为左、上、右、下。 */
    const EdgeInsets& margin() const { return margin_; }
    /** @brief 借用容器内容内边距，顺序为左、上、右、下。 */
    const EdgeInsets& padding() const { return padding_; }
    /** @brief 读取主轴相邻项间距。 */
    float spacing() const { return spacing_; }
    /** @brief 读取 Flow 行间距。 */
    float lineSpacing() const { return lineSpacing_; }
    /** @brief 读取主轴对齐。 */
    Align mainAlign() const { return mainAlign_; }
    /** @brief 读取交叉轴对齐。 */
    Align crossAlign() const { return crossAlign_; }
    /** @brief 取得最近一次 layout 生成的逻辑矩形。 */
    const LayoutRect& frame() const { return frame_; }
    /** @brief 取得最近一次 measure 的逻辑宽度。 */
    float measuredWidth() const { return measuredWidth_; }
    /** @brief 取得最近一次 measure 的逻辑高度。 */
    float measuredHeight() const { return measuredHeight_; }
    /** @brief 读取分配主轴剩余空间的扩张权重。 */
    float flexGrow() const { return flexGrow_; }
    /** @brief 读取主轴空间不足时的收缩权重；0 不参与收缩。 */
    float flexShrink() const { return flexShrink_; }
    /** @brief 查询是否脱离父容器的流式测量与定位。 */
    bool ignoreLayout() const { return ignoreLayout_; }
    /** @brief 借用拥有的子节点集合；不转移所有权。 */
    const std::vector<std::unique_ptr<Node>>& children() const { return children_; }

    /** @brief 计算当前节点与子树的期望尺寸；随后调用 layout 定位。 */
    void measure(float availableWidth = 0.0f, float availableHeight = 0.0f) {
        measure(availableWidth, availableHeight, false, false);
    }

private:
    void measure(float availableWidth, float availableHeight, bool forceWidth, bool forceHeight) {
        const float constrainedWidth = measureConstraint(width_, availableWidth, minWidth_, maxWidth_, forceWidth);
        const float constrainedHeight = measureConstraint(height_, availableHeight, minHeight_, maxHeight_, forceHeight);
        const float innerAvailableWidth = constrainedWidth > 0.0f
            ? std::max(0.0f, constrainedWidth - padding_.left - padding_.right)
            : 0.0f;
        const float innerAvailableHeight = constrainedHeight > 0.0f
            ? std::max(0.0f, constrainedHeight - padding_.top - padding_.bottom)
            : 0.0f;

        const LayoutRect content = measureContent(innerAvailableWidth, innerAvailableHeight);
        measuredWidth_ = resolveSize(width_, content.width + padding_.left + padding_.right, availableWidth, minWidth_, maxWidth_, forceWidth);
        measuredHeight_ = resolveSize(height_, content.height + padding_.top + padding_.bottom, availableHeight, minHeight_, maxHeight_, forceHeight);

        remeasureResolvedOverlayChildren();
        if (type_ == LayoutType::Stack) {
            remeasureStackFillChildren(!forceHeight);
        }
    }

public:
    /** @brief 以给定逻辑横纵坐标定位已测量的节点和子树；尺寸来自最近一次 measure。 */
    void layout(float x, float y) {
        frame_ = {x, y, measuredWidth_, measuredHeight_};

        if (children_.empty()) {
            return;
        }

        if (type_ == LayoutType::Row) {
            layoutRow();
        } else if (type_ == LayoutType::Column) {
            layoutColumn();
        } else if (type_ == LayoutType::Flow) {
            layoutFlow();
        } else {
            layoutStack();
        }
    }

private:
    static float clampSize(float value, float minValue, float maxValue) {
        const float upper = std::max(minValue, maxValue);
        return std::clamp(value, minValue, upper);
    }

    static float resolveSize(const SizeValue& size,
                             float contentSize,
                             float availableSize,
                             float minValue,
                             float maxValue,
                             bool forceAvailable = false) {
        float resolved = contentSize;
        if (forceAvailable && availableSize > 0.0f) {
            resolved = availableSize;
        } else if (size.mode == SizeMode::Fixed) {
            resolved = size.value;
        } else if (size.mode == SizeMode::Fill) {
            resolved = availableSize > 0.0f ? availableSize : contentSize;
        }
        return clampSize(resolved, minValue, maxValue);
    }

    static float measureConstraint(const SizeValue& size,
                                   float availableSize,
                                   float minValue,
                                   float maxValue,
                                   bool forceAvailable) {
        if (forceAvailable && availableSize > 0.0f) {
            return clampSize(availableSize, minValue, maxValue);
        }
        if (size.mode == SizeMode::Fixed) {
            return clampSize(size.value, minValue, maxValue);
        }
        if (size.mode == SizeMode::Fill && availableSize > 0.0f) {
            return clampSize(availableSize, minValue, maxValue);
        }
        return availableSize;
    }

    static float outerWidth(const Node& node) {
        return node.measuredWidth_ + node.margin_.left + node.margin_.right;
    }

    static float outerHeight(const Node& node) {
        return node.measuredHeight_ + node.margin_.top + node.margin_.bottom;
    }

    static float innerSpan(float total, float leading, float trailing) {
        return std::max(0.0f, total - leading - trailing);
    }

    float innerWidth() const {
        return innerSpan(frame_.width, padding_.left, padding_.right);
    }

    float innerHeight() const {
        return innerSpan(frame_.height, padding_.top, padding_.bottom);
    }

    bool isFlexibleAlongRow(const Node& child) const {
        return child.width_.mode == SizeMode::Fill || child.flexGrow_ > 0.0f;
    }

    bool isFlexibleAlongColumn(const Node& child) const {
        return child.height_.mode == SizeMode::Fill || child.flexGrow_ > 0.0f;
    }

    float childBaseMainSize(const Node& child, bool rowAxis) const {
        if (rowAxis && child.width_.mode == SizeMode::Fill) {
            return 0.0f;
        }
        if (!rowAxis && child.height_.mode == SizeMode::Fill) {
            return 0.0f;
        }
        return rowAxis ? child.measuredWidth_ : child.measuredHeight_;
    }

    float childFlexGrowWeight(const Node& child) const {
        return child.flexGrow_ > 0.0f ? child.flexGrow_ : 1.0f;
    }

    LayoutRect measureContent(float availableWidth, float availableHeight) {
        if (children_.empty()) {
            if (measureFunction_) {
                const float minimum = std::max(0.0f, minWidth_ - padding_.left - padding_.right);
                const float maximum = std::max(minimum, maxWidth_ - padding_.left - padding_.right);
                if (availableWidth > 0.0f) {
                    availableWidth = clampSize(availableWidth, minimum, maximum);
                } else if (maxWidth_ < std::numeric_limits<float>::max()) {
                    availableWidth = maximum;
                }
                return measureFunction_(availableWidth, availableHeight);
            }
            return {
                0.0f,
                0.0f,
                width_.mode == SizeMode::Fixed ? width_.value : intrinsicWidth_,
                height_.mode == SizeMode::Fixed ? height_.value : intrinsicHeight_
            };
        }

        if (type_ == LayoutType::Row) {
            return measureRowContent(availableWidth, availableHeight);
        }
        if (type_ == LayoutType::Column) {
            return measureColumnContent(availableWidth, availableHeight);
        }
        if (type_ == LayoutType::Flow) {
            return measureFlowContent(availableWidth, availableHeight);
        }

        float maxHeight = 0.0f;
        float maxWidth = 0.0f;
        for (const auto& child : children_) {
            if (child->ignoreLayout_) {
                continue;
            }
            const bool fillWidth = child->width_.mode == SizeMode::Fill;
            const bool fillHeight = child->height_.mode == SizeMode::Fill;
            child->measure(fillWidth ? 0.0f : availableWidth,
                           fillHeight ? 0.0f : availableHeight);
            const float childX = child->hasX_ ? std::max(0.0f, child->x_) : 0.0f;
            const float childY = child->hasY_ ? std::max(0.0f, child->y_) : 0.0f;
            const float childOuterWidth = fillWidth ? child->margin_.left + child->margin_.right : outerWidth(*child);
            const float childOuterHeight = fillHeight ? child->margin_.top + child->margin_.bottom : outerHeight(*child);
            maxWidth = std::max(maxWidth, childX + childOuterWidth);
            maxHeight = std::max(maxHeight, childY + childOuterHeight);
        }
        return {0.0f, 0.0f, maxWidth, maxHeight};
    }

    LayoutRect measureRowContent(float availableWidth, float availableHeight) {
        float baseTotal = 0.0f;
        float contentHeight = 0.0f;
        float growWeight = 0.0f;
        float shrinkWeight = 0.0f;

        for (size_t i = 0; i < children_.size(); ++i) {
            Node& child = *children_[i];
            if (child.ignoreLayout_) {
                continue;
            }
            const bool flexible = isFlexibleAlongRow(child);
            child.measure(flexible ? 0.0f : availableWidth, availableHeight);
            baseTotal += childBaseMainSize(child, true) + child.margin_.left + child.margin_.right;
            contentHeight = std::max(contentHeight, outerHeight(child));
            if (flexible) {
                growWeight += childFlexGrowWeight(child);
            }
            if (child.flexShrink_ > 0.0f) {
                shrinkWeight += child.flexShrink_;
            }
            if (hasNextLayoutChild(i)) {
                baseTotal += spacing_;
            }
        }

        const float remaining = availableWidth > 0.0f ? availableWidth - baseTotal : 0.0f;
        if ((remaining > 0.0f && growWeight > 0.0f) || (remaining < 0.0f && shrinkWeight > 0.0f)) {
            for (Node& childRef : derefChildren()) {
                Node& child = childRef;
                if (child.ignoreLayout_) {
                    continue;
                }
                const bool flexible = isFlexibleAlongRow(child);
                if (!flexible && !(remaining < 0.0f && child.flexShrink_ > 0.0f)) {
                    continue;
                }
                float assigned = childBaseMainSize(child, true);
                if (remaining > 0.0f && flexible) {
                    assigned += remaining * (childFlexGrowWeight(child) / growWeight);
                } else if (remaining < 0.0f && child.flexShrink_ > 0.0f) {
                    assigned += remaining * (child.flexShrink_ / shrinkWeight);
                }
                assigned = std::max(0.0f, assigned);
                child.measure(assigned, availableHeight, true, false);
                contentHeight = std::max(contentHeight, outerHeight(child));
            }
        }

        float contentWidth = 0.0f;
        contentHeight = 0.0f;
        bool hasLayoutChild = false;
        for (size_t i = 0; i < children_.size(); ++i) {
            if (children_[i]->ignoreLayout_) {
                continue;
            }
            if (hasLayoutChild) {
                contentWidth += spacing_;
            }
            contentWidth += outerWidth(*children_[i]);
            contentHeight = std::max(contentHeight, outerHeight(*children_[i]));
            hasLayoutChild = true;
        }
        return {0.0f, 0.0f, contentWidth, contentHeight};
    }

    LayoutRect measureColumnContent(float availableWidth, float availableHeight) {
        float baseTotal = 0.0f;
        float contentWidth = 0.0f;
        float growWeight = 0.0f;
        float shrinkWeight = 0.0f;

        for (size_t i = 0; i < children_.size(); ++i) {
            Node& child = *children_[i];
            if (child.ignoreLayout_) {
                continue;
            }
            const bool flexible = isFlexibleAlongColumn(child);
            child.measure(availableWidth, flexible ? 0.0f : availableHeight);
            baseTotal += childBaseMainSize(child, false) + child.margin_.top + child.margin_.bottom;
            contentWidth = std::max(contentWidth, outerWidth(child));
            if (flexible) {
                growWeight += childFlexGrowWeight(child);
            }
            if (child.flexShrink_ > 0.0f) {
                shrinkWeight += child.flexShrink_;
            }
            if (hasNextLayoutChild(i)) {
                baseTotal += spacing_;
            }
        }

        const float remaining = availableHeight > 0.0f ? availableHeight - baseTotal : 0.0f;
        if ((remaining > 0.0f && growWeight > 0.0f) || (remaining < 0.0f && shrinkWeight > 0.0f)) {
            for (Node& childRef : derefChildren()) {
                Node& child = childRef;
                if (child.ignoreLayout_) {
                    continue;
                }
                const bool flexible = isFlexibleAlongColumn(child);
                if (!flexible && !(remaining < 0.0f && child.flexShrink_ > 0.0f)) {
                    continue;
                }
                float assigned = childBaseMainSize(child, false);
                if (remaining > 0.0f && flexible) {
                    assigned += remaining * (childFlexGrowWeight(child) / growWeight);
                } else if (remaining < 0.0f && child.flexShrink_ > 0.0f) {
                    assigned += remaining * (child.flexShrink_ / shrinkWeight);
                }
                assigned = std::max(0.0f, assigned);
                child.measure(availableWidth, assigned, false, true);
                contentWidth = std::max(contentWidth, outerWidth(child));
            }
        }

        float contentHeight = 0.0f;
        bool hasLayoutChild = false;
        for (size_t i = 0; i < children_.size(); ++i) {
            if (children_[i]->ignoreLayout_) {
                continue;
            }
            if (hasLayoutChild) {
                contentHeight += spacing_;
            }
            contentHeight += outerHeight(*children_[i]);
            hasLayoutChild = true;
        }
        return {0.0f, 0.0f, contentWidth, contentHeight};
    }

    LayoutRect measureFlowContent(float availableWidth, float availableHeight) {
        float maxLineWidth = 0.0f;
        float lineWidth = 0.0f;
        float lineHeight = 0.0f;
        float totalHeight = 0.0f;
        bool hasLine = false;

        for (const auto& child : children_) {
            if (child->ignoreLayout_) {
                continue;
            }
            child->measure(availableWidth, availableHeight);
            const float childWidth = outerWidth(*child);
            const float childHeight = outerHeight(*child);
            const bool wrap = hasLine && availableWidth > 0.0f && lineWidth + spacing_ + childWidth > availableWidth;
            if (wrap) {
                maxLineWidth = std::max(maxLineWidth, lineWidth);
                totalHeight += lineHeight + lineSpacing_;
                lineWidth = childWidth;
                lineHeight = childHeight;
            } else {
                if (hasLine) {
                    lineWidth += spacing_;
                }
                lineWidth += childWidth;
                lineHeight = std::max(lineHeight, childHeight);
            }
            hasLine = true;
        }

        if (hasLine) {
            maxLineWidth = std::max(maxLineWidth, lineWidth);
            totalHeight += lineHeight;
        }
        return {0.0f, 0.0f, maxLineWidth, totalHeight};
    }

    void remeasureResolvedOverlayChildren() {
        if (children_.empty()) {
            return;
        }

        const float availableWidth = innerSpan(measuredWidth_, padding_.left, padding_.right);
        const float availableHeight = innerSpan(measuredHeight_, padding_.top, padding_.bottom);
        for (const auto& child : children_) {
            if (!child->ignoreLayout_) {
                continue;
            }

            const bool fillWidth = child->width_.mode == SizeMode::Fill;
            const bool fillHeight = child->height_.mode == SizeMode::Fill;
            const float childAvailableWidth = std::max(0.0f, availableWidth - child->margin_.left - child->margin_.right);
            const float childAvailableHeight = std::max(0.0f, availableHeight - child->margin_.top - child->margin_.bottom);
            child->measure(fillWidth ? childAvailableWidth : 0.0f,
                           fillHeight ? childAvailableHeight : 0.0f,
                           fillWidth,
                           fillHeight);
        }
    }

    void remeasureStackFillChildren(bool wrapHeight) {
        if (children_.empty()) {
            return;
        }

        const float availableWidth = innerSpan(measuredWidth_, padding_.left, padding_.right);
        const float availableHeight = innerSpan(measuredHeight_, padding_.top, padding_.bottom);
        for (const auto& child : children_) {
            const bool fillWidth = child->width_.mode == SizeMode::Fill;
            const bool fillHeight = child->height_.mode == SizeMode::Fill;
            if (!fillWidth && !fillHeight) {
                continue;
            }

            const float childAvailableWidth = std::max(0.0f, availableWidth - child->margin_.left - child->margin_.right);
            const float childAvailableHeight = std::max(0.0f, availableHeight - child->margin_.top - child->margin_.bottom);
            child->measure(childAvailableWidth,
                           childAvailableHeight,
                           fillWidth,
                           fillHeight);
        }
        // fill 宽度确定后，文本换行可能改变包裹高度；背景等 fill 高度子项随后跟进。
        if (wrapHeight && height_.mode == SizeMode::WrapContent) {
            float contentHeight = 0.0f;
            for (const auto& child : children_) {
                if (!child->ignoreLayout_ && child->height_.mode != SizeMode::Fill) {
                    contentHeight = std::max(contentHeight,
                        (child->hasY_ ? std::max(0.0f, child->y_) : 0.0f) + outerHeight(*child));
                }
            }
            measuredHeight_ = clampSize(contentHeight + padding_.top + padding_.bottom, minHeight_, maxHeight_);
            for (const auto& child : children_) {
                if (child->height_.mode == SizeMode::Fill) {
                    child->measure(std::max(0.0f, availableWidth - child->margin_.left - child->margin_.right),
                        std::max(0.0f, innerSpan(measuredHeight_, padding_.top, padding_.bottom) - child->margin_.top - child->margin_.bottom),
                        child->width_.mode == SizeMode::Fill, true);
                }
            }
        }
    }

    float mainOffset(float containerSize, float contentSize) const {
        if (mainAlign_ == Align::CENTER) {
            return (containerSize - contentSize) * 0.5f;
        }
        if (mainAlign_ == Align::END) {
            return containerSize - contentSize;
        }
        return 0.0f;
    }

    float crossOffset(float containerSize, float childOuterSize) const {
        if (crossAlign_ == Align::CENTER) {
            return (containerSize - childOuterSize) * 0.5f;
        }
        if (crossAlign_ == Align::END) {
            return containerSize - childOuterSize;
        }
        return 0.0f;
    }

    float rowTotalWidth() const {
        float total = 0.0f;
        bool hasLayoutChild = false;
        for (size_t i = 0; i < children_.size(); ++i) {
            if (children_[i]->ignoreLayout_) {
                continue;
            }
            if (hasLayoutChild) {
                total += spacing_;
            }
            total += outerWidth(*children_[i]);
            hasLayoutChild = true;
        }
        return total;
    }

    float columnTotalHeight() const {
        float total = 0.0f;
        bool hasLayoutChild = false;
        for (size_t i = 0; i < children_.size(); ++i) {
            if (children_[i]->ignoreLayout_) {
                continue;
            }
            if (hasLayoutChild) {
                total += spacing_;
            }
            total += outerHeight(*children_[i]);
            hasLayoutChild = true;
        }
        return total;
    }

    bool hasNextLayoutChild(size_t index) const {
        for (size_t next = index + 1; next < children_.size(); ++next) {
            if (!children_[next]->ignoreLayout_) {
                return true;
            }
        }
        return false;
    }

    void layoutOverlayChildren() {
        for (const auto& child : children_) {
            if (!child->ignoreLayout_) {
                continue;
            }

            const float childOuterWidth = outerWidth(*child);
            const float childOuterHeight = outerHeight(*child);
            const float childX = frame_.x + padding_.left + (child->hasX_ ? child->x_ : crossOffset(innerWidth(), childOuterWidth)) + child->margin_.left;
            const float childY = frame_.y + padding_.top + (child->hasY_ ? child->y_ : mainOffset(innerHeight(), childOuterHeight)) + child->margin_.top;
            child->layout(childX, childY);
        }
    }

    void layoutRow() {
        const float contentWidth = rowTotalWidth();
        float cursorX = frame_.x + padding_.left + mainOffset(innerWidth(), contentWidth);

        for (const auto& child : children_) {
            if (child->ignoreLayout_) {
                continue;
            }
            const float childOuterHeight = outerHeight(*child);
            const float childX = cursorX + child->margin_.left;
            const float childY = frame_.y + padding_.top + crossOffset(innerHeight(), childOuterHeight) + child->margin_.top;

            child->layout(childX, childY);
            cursorX += outerWidth(*child) + spacing_;
        }
        layoutOverlayChildren();
    }

    void layoutColumn() {
        const float contentHeight = columnTotalHeight();
        float cursorY = frame_.y + padding_.top + mainOffset(innerHeight(), contentHeight);

        for (const auto& child : children_) {
            if (child->ignoreLayout_) {
                continue;
            }
            const float childOuterWidth = outerWidth(*child);
            const float childX = frame_.x + padding_.left + crossOffset(innerWidth(), childOuterWidth) + child->margin_.left;
            const float childY = cursorY + child->margin_.top;

            child->layout(childX, childY);
            cursorY += outerHeight(*child) + spacing_;
        }
        layoutOverlayChildren();
    }

    void layoutStack() {
        for (const auto& child : children_) {
            if (child->ignoreLayout_) {
                continue;
            }
            const float childOuterWidth = outerWidth(*child);
            const float childOuterHeight = outerHeight(*child);
            const float childX = frame_.x + padding_.left + (child->hasX_ ? child->x_ : crossOffset(innerWidth(), childOuterWidth)) + child->margin_.left;
            const float childY = frame_.y + padding_.top + (child->hasY_ ? child->y_ : mainOffset(innerHeight(), childOuterHeight)) + child->margin_.top;
            child->layout(childX, childY);
        }
        layoutOverlayChildren();
    }

    void layoutFlow() {
        const float startX = frame_.x + padding_.left;
        const float startY = frame_.y + padding_.top;
        const float availableWidth = innerWidth();
        float lineWidth = 0.0f;
        float lineHeight = 0.0f;
        float cursorX = startX;
        float cursorY = startY;

        for (const auto& child : children_) {
            if (child->ignoreLayout_) {
                continue;
            }
            const float childOuterWidth = outerWidth(*child);
            const float childOuterHeight = outerHeight(*child);
            const bool wrap = cursorX > startX && availableWidth > 0.0f && lineWidth + spacing_ + childOuterWidth > availableWidth;
            if (wrap) {
                cursorX = startX;
                cursorY += lineHeight + lineSpacing_;
                lineWidth = 0.0f;
                lineHeight = 0.0f;
            }

            if (cursorX > startX) {
                cursorX += spacing_;
                lineWidth += spacing_;
            }

            child->layout(cursorX + child->margin_.left, cursorY + child->margin_.top);
            cursorX += childOuterWidth;
            lineWidth += childOuterWidth;
            lineHeight = std::max(lineHeight, childOuterHeight);
        }
        layoutOverlayChildren();
    }

    std::vector<std::reference_wrapper<Node>> derefChildren() {
        std::vector<std::reference_wrapper<Node>> refs;
        refs.reserve(children_.size());
        for (const auto& child : children_) {
            refs.push_back(*child);
        }
        return refs;
    }

    LayoutType type_ = LayoutType::Stack;
    SizeValue width_ = SizeValue::wrapContent();
    SizeValue height_ = SizeValue::wrapContent();
    EdgeInsets margin_;
    EdgeInsets padding_;
    bool hasX_ = false;
    bool hasY_ = false;
    float x_ = 0.0f;
    float y_ = 0.0f;
    float spacing_ = 0.0f;
    float lineSpacing_ = 0.0f;
    Align mainAlign_ = Align::START;
    Align crossAlign_ = Align::START;
    float minWidth_ = 0.0f;
    float minHeight_ = 0.0f;
    float maxWidth_ = std::numeric_limits<float>::max();
    float maxHeight_ = std::numeric_limits<float>::max();
    float flexGrow_ = 0.0f;
    float flexShrink_ = 0.0f;
    bool ignoreLayout_ = false;
    float measuredWidth_ = 0.0f;
    float measuredHeight_ = 0.0f;
    float intrinsicWidth_ = 0.0f;
    float intrinsicHeight_ = 0.0f;
    std::function<LayoutRect(float, float)> measureFunction_;
    LayoutRect frame_;
    std::vector<std::unique_ptr<Node>> children_;
};

} // namespace core
