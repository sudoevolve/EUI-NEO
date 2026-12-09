#include "core/runtime/runtime_spatial_index.h"
#include <random>
#include <iostream>
int main() {
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> value(-1000, 1000);
    std::vector<core::Rect> bounds;
    for (int i = 0; i < 2000; ++i)
        bounds.push_back({value(rng), value(rng), std::abs(value(rng)) * .1f + 1, std::abs(value(rng)) * .1f + 1});
    core::dsl::runtime::SpatialIndex index;
    index.rebuild(bounds);
    for (bool point : {false, true})
        for (int i = 0; i < 500; ++i) {
            core::Rect r{value(rng), value(rng), point ? 0.f : 120.f, point ? 0.f : 100.f};
            std::vector<std::size_t> expected;
            for (std::size_t j = 0; j < bounds.size(); ++j) {
                const auto &b = bounds[j];
                if (point ? b.contains(r.x, r.y)
                          : (b.x <= r.x + r.width && b.x + b.width >= r.x && b.y <= r.y + r.height &&
                             b.y + b.height >= r.y))
                    expected.push_back(j);
            }
            if (index.query(r, point) != expected) {
                std::cerr << "spatial candidates differ from exhaustive reference\n";
                return 1;
            }
        }
    return 0;
}
