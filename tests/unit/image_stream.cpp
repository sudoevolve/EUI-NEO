#include "core/render/image_stream.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace {

std::shared_ptr<const std::vector<std::uint8_t>> bytes(std::initializer_list<std::uint8_t> values) {
    return std::make_shared<const std::vector<std::uint8_t>>(values);
}

void storeP010(std::vector<std::uint8_t>& plane, std::size_t offset, std::uint16_t value) {
    const std::uint16_t packed = static_cast<std::uint16_t>(value << 6u);
    plane[offset] = static_cast<std::uint8_t>(packed & 0xffu);
    plane[offset + 1u] = static_cast<std::uint8_t>(packed >> 8u);
}

std::uint16_t loadP010(const std::uint8_t* bytes) {
    const std::uint16_t packed = static_cast<std::uint16_t>(bytes[0]) |
                                 (static_cast<std::uint16_t>(bytes[1]) << 8u);
    return static_cast<std::uint16_t>(packed >> 6u);
}

core::render::ImageFrame makeYuvFrame(core::render::ImagePixelFormat format,
                                      core::render::ImageColorSpace colorSpace,
                                      core::render::ImageColorRange colorRange) {
    constexpr std::uint32_t width = 5;
    constexpr std::uint32_t height = 3;
    constexpr std::uint32_t chromaWidth = (width + 1u) / 2u;
    constexpr std::uint32_t chromaHeight = (height + 1u) / 2u;
    const bool p010 = format == core::render::ImagePixelFormat::P010;
    const std::uint32_t yStride = p010 ? width * 2u + 6u : width + 3u;
    const std::uint32_t uvStride = p010 ? chromaWidth * 4u + 8u : chromaWidth * 2u + 4u;
    const std::uint32_t uStride = chromaWidth + 2u;
    const std::uint32_t vStride = chromaWidth + 3u;

    std::vector<std::uint8_t> yPlane(static_cast<std::size_t>(yStride) * height, 0xcd);
    std::vector<std::uint8_t> uvPlane(static_cast<std::size_t>(uvStride) * chromaHeight, 0xcd);
    std::vector<std::uint8_t> uPlane(static_cast<std::size_t>(uStride) * chromaHeight, 0xcd);
    std::vector<std::uint8_t> vPlane(static_cast<std::size_t>(vStride) * chromaHeight, 0xcd);
    for (std::uint32_t y = 0; y < height; ++y) {
        for (std::uint32_t x = 0; x < width; ++x) {
            const auto value = static_cast<std::uint16_t>(p010
                ? ((x * 131u + y * 227u + 41u) % 1024u)
                : ((x * 53u + y * 79u + 17u) % 256u));
            const std::size_t offset = static_cast<std::size_t>(y) * yStride + x * (p010 ? 2u : 1u);
            if (p010) {
                storeP010(yPlane, offset, value);
            } else {
                yPlane[offset] = static_cast<std::uint8_t>(value);
            }
        }
    }
    for (std::uint32_t y = 0; y < chromaHeight; ++y) {
        for (std::uint32_t x = 0; x < chromaWidth; ++x) {
            const auto u = static_cast<std::uint16_t>(p010
                ? ((x * 173u + y * 89u + 101u) % 1024u)
                : ((x * 61u + y * 37u + 29u) % 256u));
            const auto v = static_cast<std::uint16_t>(p010
                ? ((x * 47u + y * 211u + 317u) % 1024u)
                : ((x * 31u + y * 97u + 193u) % 256u));
            if (p010) {
                const std::size_t offset = static_cast<std::size_t>(y) * uvStride + x * 4u;
                storeP010(uvPlane, offset, u);
                storeP010(uvPlane, offset + 2u, v);
            } else if (format == core::render::ImagePixelFormat::NV12) {
                const std::size_t offset = static_cast<std::size_t>(y) * uvStride + x * 2u;
                uvPlane[offset] = static_cast<std::uint8_t>(u);
                uvPlane[offset + 1u] = static_cast<std::uint8_t>(v);
            } else {
                uPlane[static_cast<std::size_t>(y) * uStride + x] = static_cast<std::uint8_t>(u);
                vPlane[static_cast<std::size_t>(y) * vStride + x] = static_cast<std::uint8_t>(v);
            }
        }
    }

    auto y = std::make_shared<const std::vector<std::uint8_t>>(std::move(yPlane));
    auto uv = format == core::render::ImagePixelFormat::I420
        ? std::shared_ptr<const std::vector<std::uint8_t>>{}
        : std::make_shared<const std::vector<std::uint8_t>>(std::move(uvPlane));
    auto u = format == core::render::ImagePixelFormat::I420
        ? std::make_shared<const std::vector<std::uint8_t>>(std::move(uPlane))
        : uv;
    auto v = format == core::render::ImagePixelFormat::I420
        ? std::make_shared<const std::vector<std::uint8_t>>(std::move(vPlane))
        : std::shared_ptr<const std::vector<std::uint8_t>>{};
    return {std::move(y), width, height, yStride, format, 0,
            std::move(u), std::move(v), format == core::render::ImagePixelFormat::I420 ? uStride : uvStride,
            format == core::render::ImagePixelFormat::I420 ? vStride : 0, colorSpace, colorRange};
}

std::vector<std::uint8_t> referenceYuvConversion(const core::render::ImageFrame& frame) {
    const int bitDepth = frame.format == core::render::ImagePixelFormat::P010 ? 10 : 8;
    const float maxValue = static_cast<float>((1u << bitDepth) - 1u);
    const float yOffset = frame.colorRange == core::render::ImageColorRange::Limited
        ? static_cast<float>(1u << (bitDepth - 4))
        : 0.0f;
    const float yDenominator = frame.colorRange == core::render::ImageColorRange::Limited
        ? static_cast<float>(219u << (bitDepth - 8))
        : maxValue;
    const float chromaCenter = static_cast<float>(1u << (bitDepth - 1));
    const float chromaDenominator = frame.colorRange == core::render::ImageColorRange::Limited
        ? static_cast<float>(224u << (bitDepth - 8))
        : maxValue;
    float rv = 1.5748f;
    float gu = 0.187324f;
    float gv = 0.468124f;
    float bu = 1.8556f;
    if (frame.colorSpace == core::render::ImageColorSpace::BT601) {
        rv = 1.4020f;
        gu = 0.344136f;
        gv = 0.714136f;
        bu = 1.7720f;
    } else if (frame.colorSpace == core::render::ImageColorSpace::BT2020) {
        rv = 1.4746f;
        gu = 0.16455f;
        gv = 0.57135f;
        bu = 1.8814f;
    }

    std::vector<std::uint8_t> output(static_cast<std::size_t>(frame.width) * frame.height * 4u);
    for (std::uint32_t y = 0; y < frame.height; ++y) {
        for (std::uint32_t x = 0; x < frame.width; ++x) {
            std::uint16_t luma = 0;
            std::uint16_t u = 0;
            std::uint16_t v = 0;
            const auto chromaY = y / 2u;
            const auto chromaX = x / 2u;
            if (frame.format == core::render::ImagePixelFormat::P010) {
                luma = loadP010(frame.pixels->data() + static_cast<std::size_t>(y) * frame.stride + x * 2u);
                const auto* uv = frame.plane1->data() + static_cast<std::size_t>(chromaY) * frame.stride1 + chromaX * 4u;
                u = loadP010(uv);
                v = loadP010(uv + 2u);
            } else {
                luma = frame.pixels->at(static_cast<std::size_t>(y) * frame.stride + x);
                if (frame.format == core::render::ImagePixelFormat::NV12) {
                    const auto* uv = frame.plane1->data() + static_cast<std::size_t>(chromaY) * frame.stride1 + chromaX * 2u;
                    u = uv[0];
                    v = uv[1];
                } else {
                    u = frame.plane1->at(static_cast<std::size_t>(chromaY) * frame.stride1 + chromaX);
                    v = frame.plane2->at(static_cast<std::size_t>(chromaY) * frame.stride2 + chromaX);
                }
            }
            const float yValue = (static_cast<float>(luma) - yOffset) / yDenominator;
            const float uValue = (static_cast<float>(u) - chromaCenter) / chromaDenominator;
            const float vValue = (static_cast<float>(v) - chromaCenter) / chromaDenominator;
            const auto clampUnit = [](float value) { return std::clamp(value, 0.0f, 1.0f); };
            auto* pixel = output.data() + (static_cast<std::size_t>(y) * frame.width + x) * 4u;
            pixel[0] = static_cast<std::uint8_t>(std::lround(clampUnit(yValue + rv * vValue) * 255.0f));
            pixel[1] = static_cast<std::uint8_t>(std::lround(clampUnit(yValue - gu * uValue - gv * vValue) * 255.0f));
            pixel[2] = static_cast<std::uint8_t>(std::lround(clampUnit(yValue + bu * uValue) * 255.0f));
            pixel[3] = 255;
        }
    }
    return output;
}

bool verifyYuvConversions() {
    for (const auto format : {core::render::ImagePixelFormat::NV12,
                              core::render::ImagePixelFormat::I420,
                              core::render::ImagePixelFormat::P010}) {
        for (const auto colorSpace : {core::render::ImageColorSpace::BT601,
                                      core::render::ImageColorSpace::BT709,
                                      core::render::ImageColorSpace::BT2020}) {
            for (const auto colorRange : {core::render::ImageColorRange::Limited,
                                          core::render::ImageColorRange::Full}) {
                const auto frame = makeYuvFrame(format, colorSpace, colorRange);
                std::vector<std::uint8_t> converted;
                if (!frame.valid() || !frame.convertToRgba8(converted) ||
                    converted != referenceYuvConversion(frame)) {
                    return false;
                }
            }
        }
    }
    return true;
}

} // namespace

int main() {
    auto stream = std::make_shared<core::render::ImageStream>(2);
    auto pixels = std::make_shared<const std::vector<std::uint8_t>>(
        std::vector<std::uint8_t>(4u * 2u * 4u, 0x7f));

    assert(stream->submit({pixels, 4, 2, 16, core::render::ImagePixelFormat::RGBA8, 1}));
    assert(stream->hasPendingFrame());
    auto first = stream->consumeLatest();
    assert(first && first->sequence == 1);
    assert(!stream->hasPendingFrame());

    assert(stream->submit({pixels, 4, 2, 16, core::render::ImagePixelFormat::RGBA8, 2}));
    assert(stream->submit({pixels, 4, 2, 16, core::render::ImagePixelFormat::RGBA8, 3}));
    assert(stream->submit({pixels, 4, 2, 16, core::render::ImagePixelFormat::RGBA8, 4}));
    auto latest = stream->consumeLatest();
    assert(latest && latest->sequence == 4);

    assert(!stream->submit({pixels, 4, 2, 15, core::render::ImagePixelFormat::RGBA8, 5}));
    if (!stream->submit({pixels, 4, 2, 16, core::render::ImagePixelFormat::BGRA8, 6})) {
        return 1;
    }
    auto bgraLatest = stream->consumeLatest();
    if (!bgraLatest || bgraLatest->sequence != 6 || bgraLatest->format != core::render::ImagePixelFormat::BGRA8) {
        return 1;
    }

    std::vector<std::uint8_t> converted;
    const auto bgra = std::make_shared<const std::vector<std::uint8_t>>(
        std::vector<std::uint8_t>{1, 2, 3, 255});
    const core::render::ImageFrame bgraFrame{bgra, 1, 1, 4, core::render::ImagePixelFormat::BGRA8, 0};
    if (!bgraFrame.convertToRgba8(converted) || converted != std::vector<std::uint8_t>{3, 2, 1, 255}) {
        return 1;
    }
    if (!stream->submit({bgra, 1, 1, 4, core::render::ImagePixelFormat::BGRA8, 7})) {
        return 1;
    }
    auto bgraPixelFrame = stream->consumeLatest();
    if (!bgraPixelFrame || !bgraPixelFrame->convertToRgba8(converted) ||
        converted != std::vector<std::uint8_t>{3, 2, 1, 255}) {
        return 1;
    }

    // 回归测试：多像素 BGRA8/RGBA8 转换必须逐像素前进，不能只写行首 4 字节。
    // 历史 bug：内层循环的 destination 指针从不前进，导致每行只剩最后一个像素。
    {
        // 4x1 BGRA8：源 4 个像素 B/G/R/A 各不相同
        const auto bgraWide = std::make_shared<const std::vector<std::uint8_t>>(
            std::vector<std::uint8_t>{
                1, 2, 3, 255,     // BGRA -> RGBA (3,2,1,255)
                4, 5, 6, 255,     // BGRA -> RGBA (6,5,4,255)
                7, 8, 9, 255,     // BGRA -> RGBA (9,8,7,255)
                10, 11, 12, 255,  // BGRA -> RGBA (12,11,10,255)
            });
        const core::render::ImageFrame bgraWideFrame{
            bgraWide, 4, 1, 16, core::render::ImagePixelFormat::BGRA8, 0};
        if (!bgraWideFrame.convertToRgba8(converted) ||
            converted != std::vector<std::uint8_t>{
                            3, 2, 1, 255, 6, 5, 4, 255, 9, 8, 7, 255, 12, 11, 10, 255}) {
            return 1;
        }
    }
    {
        // 2x2 RGBA8：源 4 个像素 R/G/B/A 各不相同
        const auto rgbaWide = std::make_shared<const std::vector<std::uint8_t>>(
            std::vector<std::uint8_t>{
                10, 20, 30, 255, 40, 50, 60, 255,
                70, 80, 90, 255, 100, 110, 120, 255,
            });
        const core::render::ImageFrame rgbaWideFrame{
            rgbaWide, 2, 2, 8, core::render::ImagePixelFormat::RGBA8, 0};
        if (!rgbaWideFrame.convertToRgba8(converted) ||
            converted != std::vector<std::uint8_t>{
                            10, 20, 30, 255, 40, 50, 60, 255,
                            70, 80, 90, 255, 100, 110, 120, 255}) {
            return 1;
        }
    }

    // Non-tight rows must ignore padding and preserve straight alpha byte-for-byte.
    // The last column is transparent, matching images where the historical bug
    // erased all visible columns despite convertToRgba8 returning true.
    for (const auto format : {core::render::ImagePixelFormat::RGBA8,
                              core::render::ImagePixelFormat::BGRA8}) {
        const std::vector<std::uint8_t> expected{
            1, 2, 3, 255, 4, 5, 6, 128, 7, 8, 9, 0,
            10, 11, 12, 64, 13, 14, 15, 255, 16, 17, 18, 0};
        std::vector<std::uint8_t> padded(32, 0xee);
        for (std::size_t y = 0; y < 2; ++y) {
            for (std::size_t x = 0; x < 3; ++x) {
                const auto input = (y * 3 + x) * 4;
                const auto output = y * 16 + x * 4;
                const bool bgra = format == core::render::ImagePixelFormat::BGRA8;
                padded[output] = expected[input + (bgra ? 2 : 0)];
                padded[output + 1] = expected[input + 1];
                padded[output + 2] = expected[input + (bgra ? 0 : 2)];
                padded[output + 3] = expected[input + 3];
            }
        }
        const core::render::ImageFrame frame{
            std::make_shared<const std::vector<std::uint8_t>>(padded), 3, 2, 16, format, 8};
        converted.assign(64, 0xaa); // reuse an output buffer, including truncation
        if (!frame.convertToRgba8(converted) || converted != expected || *frame.pixels != padded) {
            return 1;
        }
        if (!stream->submit(frame)) {
            return 1;
        }
        const auto consumed = stream->consumeLatest();
        if (!consumed || !consumed->convertToRgba8(converted) || converted != expected) {
            return 1;
        }
    }

    const auto nv12Y = bytes({128});
    const auto nv12UV = bytes({128, 128});
    core::render::ImageFrame nv12{nv12Y, 1, 1, 1, core::render::ImagePixelFormat::NV12, 0,
                                  nv12UV, nullptr, 2, 0,
                                  core::render::ImageColorSpace::BT709,
                                  core::render::ImageColorRange::Full};
    assert(nv12.valid());
    assert(nv12.convertToRgba8(converted));
    assert((converted == std::vector<std::uint8_t>{128, 128, 128, 255}));

    const auto i420Y = bytes({128});
    const auto i420U = bytes({128});
    const auto i420V = bytes({128});
    core::render::ImageFrame i420{i420Y, 1, 1, 1, core::render::ImagePixelFormat::I420, 0,
                                  i420U, i420V, 1, 1,
                                  core::render::ImageColorSpace::BT601,
                                  core::render::ImageColorRange::Full};
    assert(i420.convertToRgba8(converted));
    assert(converted[0] == 128 && converted[1] == 128 && converted[2] == 128);

    const auto p010Y = bytes({0, 128});
    const auto p010UV = bytes({0, 128, 0, 128});
    core::render::ImageFrame p010{p010Y, 1, 1, 2, core::render::ImagePixelFormat::P010, 0,
                                  p010UV, nullptr, 4, 0,
                                  core::render::ImageColorSpace::BT2020,
                                  core::render::ImageColorRange::Full};
    assert(p010.convertToRgba8(converted));
    assert((converted == std::vector<std::uint8_t>{128, 128, 128, 255}));
    if (!verifyYuvConversions()) {
        return 1;
    }
    return 0;
}
