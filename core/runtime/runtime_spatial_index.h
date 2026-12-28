#pragma once
#include "core/render/render_types.h"
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>
namespace core::dsl::runtime {
struct PaintBoundsInstance;
// Conservative child bounds; exact clipping, hit shapes, and paint order are
// still checked by the existing traversal. Rebuilt only when geometry changes.
class SpatialIndex {
    struct Item {
        Rect bounds;
        std::size_t order;
    };
    struct Node {
        Rect bounds;
        int left = -1, right = -1;
        std::size_t begin = 0, end = 0;
    };
    std::vector<Item> items_;
    std::vector<Node> nodes_;
    mutable std::vector<std::size_t> result_;
    static Rect unite(const Rect &a, const Rect &b) {
        const float x = std::min(a.x, b.x), y = std::min(a.y, b.y);
        return {x, y, std::max(a.x + a.width, b.x + b.width) - x, std::max(a.y + a.height, b.y + b.height) - y};
    }
    int build(std::size_t begin, std::size_t end) {
        const int id = static_cast<int>(nodes_.size());
        Rect bounds = items_[begin].bounds;
        for (auto i = begin + 1; i < end; ++i)
            bounds = unite(bounds, items_[i].bounds);
        nodes_.push_back({bounds, -1, -1, begin, end});
        if (end - begin > 8) {
            const bool x = bounds.width >= bounds.height;
            const auto mid = begin + (end - begin) / 2;
            std::nth_element(items_.begin() + begin, items_.begin() + mid, items_.begin() + end,
                             [x](const auto &a, const auto &b) {
                                 return x ? a.bounds.x + a.bounds.width * .5f < b.bounds.x + b.bounds.width * .5f
                                          : a.bounds.y + a.bounds.height * .5f < b.bounds.y + b.bounds.height * .5f;
                             });
            const auto left = build(begin, mid), right = build(mid, end);
            nodes_[id].left = left;
            nodes_[id].right = right;
        }
        return id;
    }
    static bool overlaps(const Rect &a, const Rect &b, bool point) {
        if (point)
            return a.contains(b.x, b.y);
        return a.x <= b.x + b.width && a.x + a.width >= b.x && a.y <= b.y + b.height && a.y + a.height >= b.y;
    }
    void query(int id, const Rect &region, bool point) const {
        const auto &n = nodes_[id];
        if (!overlaps(n.bounds, region, point))
            return;
        if (n.left >= 0) {
            query(n.left, region, point);
            query(n.right, region, point);
            return;
        }
        for (auto i = n.begin; i < n.end; ++i)
            if (overlaps(items_[i].bounds, region, point))
                result_.push_back(items_[i].order);
    }

  public:
    std::uint64_t epoch = 0, geometry = 0;
    // Same order as orderedChildren. A null slot must receive a normal update.
    // Instance storage invalidates its epoch before erasing any bounds.
    std::uint64_t idleEpoch = 0;
    std::vector<const PaintBoundsInstance*> idleChildren;
    bool allBlocked = false;
    void rebuild(const std::vector<Rect> &bounds) {
        items_.clear();
        nodes_.clear();
        items_.reserve(bounds.size());
        // Splitting stops at eight items. Every non-root leaf has at least
        // four items, and a binary tree with L leaves has 2L - 1 nodes.
        nodes_.reserve(std::max<std::size_t>(1, bounds.size() / 2));
        for (std::size_t i = 0; i < bounds.size(); ++i)
            items_.push_back({bounds[i], i});
        if (!items_.empty())
            build(0, items_.size());
    }
    const std::vector<std::size_t> &query(const Rect &region, bool point) const {
        result_.clear();
        if (!nodes_.empty())
            query(0, region, point);
        std::sort(result_.begin(), result_.end());
        return result_;
    }
};
} // namespace core::dsl::runtime
