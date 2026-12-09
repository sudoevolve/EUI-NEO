#include "core/runtime/runtime_dirty.h"

#include <iostream>
#include <vector>

namespace {

bool expectRectCount(const std::string& label, const std::vector<core::Rect>& rects, std::size_t expected) {
    if (rects.size() == expected) {
        return true;
    }
    std::cerr << label << ": expected " << expected << " rects, got " << rects.size() << "\n";
    return false;
}

bool distantRectsStaySeparate() {
    const std::vector<core::dsl::runtime::LogicalDirtyRect> dirtyRects{
        {0.0f, 0.0f, 20.0f, 20.0f},
        {760.0f, 560.0f, 20.0f, 20.0f}
    };
    const std::vector<core::Rect> resolved = core::dsl::resolveDirtyRects(dirtyRects, 800, 600, 1.0f);
    return expectRectCount("distant rects", resolved, 2);
}

bool overlappingRectsMerge() {
    const std::vector<core::dsl::runtime::LogicalDirtyRect> dirtyRects{
        {10.0f, 10.0f, 30.0f, 30.0f},
        {35.0f, 35.0f, 30.0f, 30.0f}
    };
    const std::vector<core::Rect> resolved = core::dsl::resolveDirtyRects(dirtyRects, 800, 600, 1.0f);
    return expectRectCount("overlapping rects", resolved, 1);
}

bool nearbySmallRectsUseOnePass() {
    const std::vector<core::dsl::runtime::LogicalDirtyRect> dirtyRects{
        {0.0f, 0.0f, 20.0f, 20.0f},
        {30.0f, 0.0f, 20.0f, 20.0f},
        {60.0f, 0.0f, 20.0f, 20.0f}
    };
    const std::vector<core::Rect> resolved = core::dsl::resolveDirtyRects(dirtyRects, 800, 600, 1.0f);
    return expectRectCount("nearby small rects", resolved, 1);
}

bool widelySpacedRectsAvoidWastefulMerge() {
    const std::vector<core::dsl::runtime::LogicalDirtyRect> dirtyRects{
        {0.0f, 0.0f, 20.0f, 20.0f},
        {300.0f, 0.0f, 20.0f, 20.0f},
        {600.0f, 0.0f, 20.0f, 20.0f}
    };
    const std::vector<core::Rect> resolved = core::dsl::resolveDirtyRects(dirtyRects, 800, 600, 1.0f);
    return expectRectCount("widely spaced rects", resolved, 3);
}

} // namespace

int main() {
    bool ok = true;
    ok = distantRectsStaySeparate() && ok;
    ok = overlappingRectsMerge() && ok;
    ok = nearbySmallRectsUseOnePass() && ok;
    ok = widelySpacedRectsAvoidWastefulMerge() && ok;
    std::vector<core::dsl::runtime::LogicalDirtyRect> trail;
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x)
            trail.push_back({float(x * 350), float(y * 250), 10, 10});
    const auto clustered = core::dsl::resolveDirtyRects(trail, 1000, 800, 1);
    float area = 0;
    for (const auto &r : clustered)
        area += core::dsl::rectArea(r);
    if (clustered.size() > 8 || area > 10000) {
        std::cerr << "fragmented damage expanded to viewport\n";
        ok = false;
    }
    for (const auto &original : trail) {
        bool covered = false;
        for (const auto &r : clustered)
            covered =
                covered || (r.x <= original.x && r.y <= original.y && r.x + r.width >= original.x + original.width &&
                            r.y + r.height >= original.y + original.height);
        if (!covered) {
            std::cerr << "damage clustering omitted pixels\n";
            ok = false;
        }
    }
    return ok ? 0 : 1;
}
