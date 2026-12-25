#pragma once

#include <core/render/shadertoy.h>

#include "core/render/image_stream.h"
#include "core/render/gpu_image.h"
#include "core/render/primitive_geometry.h"
#include "core/render/render_surface.h"
#include "core/window/window_types.h"

#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

namespace core {
struct Color;
struct Rect;
} // namespace core

namespace core::render {

enum class TextAtlasPageKind {
    Gray,
    Color
};

struct TextAtlasPageData {
    TextAtlasPageKind kind = TextAtlasPageKind::Gray;
    int width = 0;
    int height = 0;
    int usedWidth = 0;
    int usedHeight = 0;
    int channels = 0;
    std::uint64_t generation = 0;
    const unsigned char* pixels = nullptr;
};

struct TextDrawCommand {
    const float* vertices = nullptr;
    std::size_t vertexFloatCount = 0;
    core::Color color{};
    TextAtlasPageData grayAtlas{};
    TextAtlasPageData colorAtlas{};
};

// One instance expands to corners 012,023. Non-quad triangles use 012,022.
struct TextQuad {
    float corners[4][4]; // screen xy, atlas uv or local xy
    float shape[3];     // glyph flags per triangle, or negative radius tag and half size
    std::uint8_t color[4];

    void setColor(const Color& c) {
        const auto byte = [](float v) {
            return static_cast<std::uint8_t>(std::min(1.f, std::max(0.f, v)) * 255.f + .5f);
        };
        color[0] = byte(c.r);
        color[1] = byte(c.g);
        color[2] = byte(c.b);
        color[3] = byte(c.a);
    }

    // Consume two triangles only when the shared corners and atlas agree.
    std::size_t glyph(const float* v, std::size_t remaining, const Color& tint) {
        const bool quad = remaining >= 6 && v[4] == v[9] && v[4] == v[14] && v[4] == v[29] &&
                          std::equal(v, v + 5, v + 15) && std::equal(v + 10, v + 15, v + 20);
        for (int i = 0; i < 3; ++i) {
            std::copy_n(v + i * 5, 4, corners[i]);
            shape[i] = v[i * 5 + 4];
        }
        std::copy_n(v + (quad ? 25 : 10), 4, corners[3]);
        setColor(tint);
        return quad ? 6 : 3;
    }

    bool solidRect(const RoundedRectDrawCommand& c) {
        if (c.vertices.size() != 6 || c.gradient.enabled || c.shadowPass || c.border.width > 0 ||
            c.backdropBlur > 0 || c.radius < 0) return false;
        const int indices[] = {0, 1, 2, 5};
        shape[0] = -1.f - c.radius;
        shape[1] = c.rect.width * .5f;
        shape[2] = c.rect.height * .5f;
        for (int i = 0; i < 4; ++i) {
            const auto& v = c.vertices[indices[i]];
            if (v.screen.z != 1.f) return false;
            corners[i][0] = v.screen.x;
            corners[i][1] = v.screen.y;
            corners[i][2] = v.local.x - (c.rect.x + shape[1]);
            corners[i][3] = v.local.y - (c.rect.y + shape[2]);
        }
        Color fill = c.fillColor;
        fill.a *= c.opacity;
        setColor(fill);
        return true;
    }
};
static_assert(sizeof(TextQuad) == 80, "Unexpected instance layout");
constexpr std::size_t textPageQuads = 8192;

struct RenderFrameStats {
    bool rendered = false;
    bool fullPaint = false;
    bool usedRenderCache = false;
    bool renderCacheRecreated = false;
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    int dirtyRectCount = 0;
    std::uint64_t dirtyPixels = 0;
    std::uint64_t blitPixels = 0;
    int clearCalls = 0;
    int renderDirectPasses = 0;
    int cacheBlits = 0;
    int backendRenderPasses = 0;
    std::uint64_t backendRenderPassPixels = 0;
    int backendCopyRegions = 0;
    int backendBarriers = 0;
    int backendSubmits = 0;
    int backendPresents = 0;
    std::uint64_t backendPresentPixels = 0;
    int backendIncrementalPresents = 0;
    int backendIncrementalPresentSupported = 0;
    int backendResolveDraws = 0;
    std::uint64_t mixedRectInstances = 0;
    int textBatchFlushes = 0;
    std::uint64_t textBatchVertices = 0;
    std::uint64_t textBatchUploadBytes = 0;
    double backendFenceWaitMs = 0.0;
    double backendAcquireMs = 0.0;
    double backendSubmitMs = 0.0;
    double backendPresentWaitMs = 0.0;
    double backendGpuRenderMs = 0.0;
    bool backendGpuTimingAvailable = false;
    int backdropCaptures = 0;
    int backdropCaptureReuses = 0;
    int rectDraws = 0;
    int polygonDraws = 0;
    int textPrepares = 0;
    int textDraws = 0;
    int imageDraws = 0;
    int shadertoyDraws = 0;
    int retainedLayerHits = 0;
    int retainedLayerMisses = 0;
    int retainedLayerDraws = 0;
    int retainedLayerRebuilds = 0;
};

enum class RenderCacheBlitMode {
    Full,
    Dirty,
    Existing
};

inline core::Rect clampRenderRect(const core::Rect& rect, int width, int height) {
    const float maxWidth = static_cast<float>(std::max(0, width));
    const float maxHeight = static_cast<float>(std::max(0, height));
    const float left = std::clamp(std::floor(rect.x), 0.0f, maxWidth);
    const float top = std::clamp(std::floor(rect.y), 0.0f, maxHeight);
    const float right = std::clamp(std::ceil(rect.x + rect.width), left, maxWidth);
    const float bottom = std::clamp(std::ceil(rect.y + rect.height), top, maxHeight);
    return {left, top, right - left, bottom - top};
}

inline std::vector<core::Rect> clampRenderRects(const std::vector<core::Rect>& rects, int width, int height) {
    std::vector<core::Rect> result;
    result.reserve(rects.size());
    for (const core::Rect& rect : rects) {
        const core::Rect clamped = clampRenderRect(rect, width, height);
        if (clamped.width > 0.0f && clamped.height > 0.0f) {
            result.push_back(clamped);
        }
    }
    return result;
}

inline std::uint64_t renderRectAreaPixels(const core::Rect& rect) {
    return static_cast<std::uint64_t>(std::max(0.0f, rect.width)) *
           static_cast<std::uint64_t>(std::max(0.0f, rect.height));
}

inline std::uint64_t renderRectAreaPixels(const std::vector<core::Rect>& rects) {
    std::uint64_t pixels = 0;
    for (const core::Rect& rect : rects) {
        pixels += renderRectAreaPixels(rect);
    }
    return pixels;
}

inline bool renderRectsIntersect(const core::Rect& a, const core::Rect& b) {
    return a.x < b.x + b.width &&
           a.x + a.width > b.x &&
           a.y < b.y + b.height &&
           a.y + a.height > b.y;
}

inline core::Rect unionRenderRect(const core::Rect& a, const core::Rect& b) {
    const float left = std::min(a.x, b.x);
    const float top = std::min(a.y, b.y);
    const float right = std::max(a.x + a.width, b.x + b.width);
    const float bottom = std::max(a.y + a.height, b.y + b.height);
    return {left, top, right - left, bottom - top};
}

inline bool shouldMergeRenderRects(const core::Rect& a, const core::Rect& b) {
    if (renderRectsIntersect(a, b)) {
        return true;
    }
    const std::uint64_t separateArea = renderRectAreaPixels(a) + renderRectAreaPixels(b);
    if (separateArea == 0) {
        return true;
    }
    const std::uint64_t mergedArea = renderRectAreaPixels(unionRenderRect(a, b));
    return static_cast<double>(mergedArea) <= static_cast<double>(separateArea) * 1.25;
}

inline std::vector<core::Rect> mergeRenderRects(std::vector<core::Rect> rects) {
    bool changed = true;
    while (changed) {
        changed = false;
        for (std::size_t i = 0; i < rects.size() && !changed; ++i) {
            for (std::size_t j = i + 1; j < rects.size(); ++j) {
                if (shouldMergeRenderRects(rects[i], rects[j])) {
                    rects[i] = unionRenderRect(rects[i], rects[j]);
                    rects.erase(rects.begin() + static_cast<std::ptrdiff_t>(j));
                    changed = true;
                    break;
                }
            }
        }
    }
    return rects;
}

inline core::Rect fullRenderRect(int width, int height) {
    return {0.0f, 0.0f, static_cast<float>(std::max(0, width)), static_cast<float>(std::max(0, height))};
}

class RenderBackend {
public:
    using TextureHandle = void*;
    using LayerHandle = void*;
    using ShaderToyHandle = void*;

    virtual ~RenderBackend() = default;

    virtual GpuDeviceInfo gpuDeviceInfo() const { return {}; }
    virtual bool acceptsGpuImage(const GpuImage& image) { (void)image; return false; }
    virtual TextureHandle createGpuTexture(const std::shared_ptr<const GpuImage>& image) {
        (void)image;
        return nullptr;
    }

    virtual bool initialize() = 0;
    virtual bool valid() const = 0;
    virtual void makeCurrent() = 0;
    virtual void beginFrame(const RenderSurface& surface) = 0;
    virtual void present() = 0;
    virtual bool ensureRenderCache(int width, int height) = 0;
    virtual bool renderCacheWasRecreated() const = 0;
    virtual void releaseRenderCache() = 0;
    virtual void beginRenderCacheFrame(int width,
                                       int height,
                                       const std::vector<core::Rect>& repaintRects = {}) = 0;
    virtual void endRenderCacheFrame() = 0;
    virtual void blitRenderCache(int width,
                                 int height,
                                 RenderCacheBlitMode mode = RenderCacheBlitMode::Full,
                                 const std::vector<core::Rect>& dirtyRects = {}) = 0;
    virtual LayerHandle createLayer(int width, int height) {
        (void)width;
        (void)height;
        return nullptr;
    }
    virtual bool resizeLayer(LayerHandle layer, int width, int height) {
        (void)layer;
        (void)width;
        (void)height;
        return false;
    }
    virtual void destroyLayer(LayerHandle layer) {
        (void)layer;
    }
    virtual bool beginLayerFrame(LayerHandle layer, int width, int height) {
        (void)layer;
        (void)width;
        (void)height;
        return false;
    }
    virtual void endLayerFrame() {}
    virtual TextureHandle layerTexture(LayerHandle layer) {
        (void)layer;
        return nullptr;
    }
    virtual ShaderToyHandle createShaderToy(const ShaderToyGraph& graph, ShaderToyError* error) {
        (void)graph;
        if (error != nullptr) {
            error->code = ShaderToyErrorCode::Unsupported;
        }
        return nullptr;
    }
    virtual TextureHandle renderShaderToy(ShaderToyHandle handle,
                                          const ShaderToyGraph& graph,
                                          int width,
                                          int height,
                                          const ShaderToyFrameData& frame,
                                          bool paused,
                                          bool reset,
                                          ShaderToyError* error) {
        (void)handle;
        (void)graph;
        (void)width;
        (void)height;
        (void)frame;
        (void)paused;
        (void)reset;
        if (error != nullptr) {
            error->code = ShaderToyErrorCode::Unsupported;
        }
        return nullptr;
    }
    virtual void destroyShaderToy(ShaderToyHandle handle) { (void)handle; }
    virtual bool readShaderToyPixel(ShaderToyHandle handle, float* rgba) {
        (void)handle;
        (void)rgba;
        return false;
    }
    virtual bool readShaderToyPixels(ShaderToyHandle handle,
                                     float* rgba,
                                     std::size_t floatCount) {
        if (floatCount < 4) return false;
        return readShaderToyPixel(handle, rgba);
    }
    virtual void clear(const core::Color& color) = 0;
    virtual void setScissor(bool enabled, const core::Rect& rect, int framebufferHeight) = 0;
    virtual void prepareBackdropBlur(const core::Rect& bounds, float blur, int windowWidth, int windowHeight) = 0;
    virtual void drawRoundedRect(const RoundedRectDrawCommand& command, int windowWidth, int windowHeight) = 0;
    virtual void drawPolygon(const PolygonDrawCommand& command, int windowWidth, int windowHeight) = 0;
    virtual void drawText(const TextDrawCommand& command, int windowWidth, int windowHeight) = 0;
    virtual TextureHandle createTexture(const unsigned char* pixels, int width, int height) {
        (void)pixels;
        (void)width;
        (void)height;
        return nullptr;
    }
    virtual bool updateTexture(TextureHandle handle, const unsigned char* pixels, int width, int height) {
        (void)handle;
        (void)pixels;
        (void)width;
        (void)height;
        return false;
    }
    // Optional native multi-plane path for video-like ImageStream frames.
    // Backends without an implementation continue through the RGBA fallback.
    virtual TextureHandle createDynamicTexture(const ImageFrame& frame) {
        (void)frame;
        return nullptr;
    }
    virtual bool updateDynamicTexture(TextureHandle handle, const ImageFrame& frame) {
        (void)handle;
        (void)frame;
        return false;
    }
    virtual void destroyTexture(TextureHandle handle) {
        (void)handle;
    }
    virtual void drawTexture(TextureHandle handle,
                             const float* vertices,
                             std::size_t vertexFloatCount,
                             const core::Color& tint,
                             const core::Rect& rect,
                             float radius,
                             float blur,
                             int windowWidth,
                             int windowHeight) {
        (void)handle;
        (void)vertices;
        (void)vertexFloatCount;
        (void)tint;
        (void)rect;
        (void)radius;
        (void)blur;
        (void)windowWidth;
        (void)windowHeight;
    }
    virtual void drawLayerTexture(TextureHandle handle,
                                  const float* vertices,
                                  std::size_t vertexFloatCount,
                                  const core::Rect& rect,
                                  int windowWidth,
                                  int windowHeight) {
        drawTexture(handle,
                    vertices,
                    vertexFloatCount,
                    {1.0f, 1.0f, 1.0f, 1.0f},
                    rect,
                    0.0f,
                    0.0f,
                    windowWidth,
                    windowHeight);
    }

protected:
    inline static std::atomic<std::uint64_t> nextDeviceIdentity_{1};
    const std::uint64_t deviceIdentity_ = nextDeviceIdentity_.fetch_add(1, std::memory_order_relaxed);
};

std::unique_ptr<RenderBackend> createRenderBackend(core::window::Handle window, RenderBackend* shareBackend = nullptr, bool transparent = false);
core::window::RenderApi windowRenderApi();
void initializeRenderBackendLoader();

RenderBackend*& activeRenderBackendSlot();
RenderBackend* activeRenderBackend();
RenderFrameStats& currentRenderFrameStats();
RenderFrameStats& lastRenderFrameStatsSlot();
void beginRenderFrameStats(int framebufferWidth, int framebufferHeight);
void publishRenderFrameStats();
const RenderFrameStats& lastRenderFrameStats();

class ScopedRenderBackend {
public:
    explicit ScopedRenderBackend(RenderBackend& backend)
        : previous_(activeRenderBackendSlot()) {
        activeRenderBackendSlot() = &backend;
    }

    ~ScopedRenderBackend() {
        activeRenderBackendSlot() = previous_;
    }

    ScopedRenderBackend(const ScopedRenderBackend&) = delete;
    ScopedRenderBackend& operator=(const ScopedRenderBackend&) = delete;

private:
    RenderBackend* previous_ = nullptr;
};

} // namespace core::render
