#pragma once

#include <core/render/shadertoy_primitive.h>

#include "core/dsl.h"
#include "core/render/image.h"
#include "core/render/primitive.h"
#include "core/render/text.h"
#include "core/runtime/runtime_geometry.h"

#include <cstddef>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::dsl::runtime {

struct ElementSnapshot {
    std::string id;
    ElementKind kind = ElementKind::Stack;
    int zIndex = 0;
    std::size_t childCount = 0;
    bool clip = false;
    bool stackingContext = false;

    bool operator==(const ElementSnapshot& other) const {
        return id == other.id &&
               kind == other.kind &&
               zIndex == other.zIndex &&
               clip == other.clip &&
               childCount == other.childCount && stackingContext == other.stackingContext;
    }

    bool operator!=(const ElementSnapshot& other) const {
        return !(*this == other);
    }
};

// The full pointer state lives in InteractionInstance. Animation only needs
// these two targets, even when the element is no longer interactive.
struct InteractionVisualState {
    bool hover = false;
    bool pressed = false;
};

struct RectInstance {
    std::unique_ptr<RoundedRectPrimitive> primitive = std::make_unique<RoundedRectPrimitive>();
    InteractionVisualState interaction;
    bool initialized = false;
    bool seen = false;
    SmoothedValue<float> hoverBlend;
    SmoothedValue<float> pressBlend;
    AnimatedValue<LayoutRect> frame;
    AnimatedValue<Color> color;
    Gradient gradient;
    AnimatedValue<float> radius;
    AnimatedValue<float> blur;
    AnimatedValue<float> opacity;
    AnimatedValue<Border> border;
    AnimatedValue<Shadow> shadow;
    AnimatedValue<Transform> transform;
};

struct PolygonInstance {
    std::unique_ptr<PolygonPrimitive> primitive = std::make_unique<PolygonPrimitive>();
    InteractionVisualState interaction;
    bool initialized = false;
    bool seen = false;
    SmoothedValue<float> hoverBlend;
    SmoothedValue<float> pressBlend;
    AnimatedValue<LayoutRect> frame;
    AnimatedValue<Color> color;
    AnimatedValue<float> radius;
    AnimatedValue<float> opacity;
    AnimatedValue<Transform> transform;
    std::vector<Vec2> points;
    float strokeWidth = 0.0f;
};

struct TextInstance {
    std::unique_ptr<TextPrimitive> primitive = std::make_unique<TextPrimitive>();
    bool initialized = false;
    bool seen = false;
    float preparedDpiScale = 0.0f;
    AnimatedValue<LayoutRect> frame;
    AnimatedValue<Color> color;
    AnimatedValue<float> opacity;
    AnimatedValue<Transform> transform;
    std::string text;
    std::string fontFamily;
    float fontSize = 16.0f;
    int fontWeight = 400;
    float maxWidth = 0.0f;
    bool wrap = false;
    core::overflow overflow = core::overflow::Visible;
    int maxLines = 0;
    HorizontalAlign horizontalAlign = HorizontalAlign::Left;
    VerticalAlign verticalAlign = VerticalAlign::Top;
    float lineHeight = 0.0f;
    std::string contentDirtyKey;
};

struct ImageInstance {
    std::unique_ptr<ImagePrimitive> primitive = std::make_unique<ImagePrimitive>();
    bool initialized = false;
    bool seen = false;
    AnimatedValue<LayoutRect> frame;
    AnimatedValue<Color> tint;
    AnimatedValue<float> radius;
    AnimatedValue<float> blur;
    AnimatedValue<float> opacity;
    AnimatedValue<Transform> transform;
    std::string source;
    std::shared_ptr<render::ImageStream> stream;
    std::shared_ptr<const render::GpuImage> gpuImage;
    std::uint64_t gpuImageRevision = 0;
    std::string svgSource;
    bool flipVertically = false;
    ImageFit fit = ImageFit::Cover;
    bool hasCoverViewport = false;
    Vec2 coverViewportSize;
    Vec2 coverViewportOffset;
};

struct ShaderToyInstance {
    std::unique_ptr<ShaderToyPrimitive> primitive = std::make_unique<ShaderToyPrimitive>();
    bool initialized = false;
    bool seen = false;
    AnimatedValue<LayoutRect> frame;
    AnimatedValue<float> radius;
    AnimatedValue<float> opacity;
    AnimatedValue<Transform> transform;
    std::uint64_t graphHash = 0;
    std::uint64_t resetKey = 0;
    std::uint64_t reportedErrorHash = 0;
};

struct InteractionInstance {
    InteractionState state;
    bool contextActive = false;
    bool contextDragged = false;
    double contextStartX = 0.0;
    double contextStartY = 0.0;
    bool seen = false;
};

struct DirtyKeyInstance {
    std::string key;
    Rect rect;
    bool initialized = false;
    bool seen = false;
};

struct LayoutInstance {
    AnimatedValue<Transform> transform;
    AnimatedValue<float> opacity;
    bool seen = false;
};

struct ScrollStateInstance {
    double offset = 0.0;
    double configuredOffset = 0.0;
    double maxOffset = 0.0;
    float step = 48.0f;
    float velocity = 0.0f;
    double dragStartOffset = 0.0;
    Rect dirtyRect;
    bool hasDirtyRect = false;
    bool initialized = false;
    bool seen = false;
};

struct SliderStateInstance {
    float value = 0.0f;
    float width = 0.0f;
    float knobSize = 0.0f;
    Rect dirtyRect;
    bool hasDirtyRect = false;
    bool initialized = false;
    bool dragging = false;
    bool seen = false;
};

struct TimerInstance {
    float seconds = 0.0f;
    float elapsed = 0.0f;
    bool seen = false;
    bool active = false;
};

struct PaintBoundsInstance {
    Rect hitSubtree;
    Rect own;
    Rect subtree;
    int drawCost = 0;
    bool hasOwn = false;
    bool hasSubtree = false;
    bool subtreeAnimating = false;
    bool seen = false;
    // Keep the untransformed layout target across compositions with the same id.
    // Animated, clipped paint bounds cannot be used to detect a target change.
    LayoutRect targetFrame;
    bool hasTargetFrame = false;
    bool idleLeaf = false;
    bool inheritedTransformActive = false;
};

struct RetainedLayerInstance {
    render::RenderBackend::LayerHandle handle = nullptr;
    Rect bounds;
    std::uint64_t signature = 0;
    int width = 0;
    int height = 0;
    Rect pendingBounds;
    std::uint64_t pendingSignature = 0;
    int pendingWidth = 0;
    int pendingHeight = 0;
    int pendingStableFrames = 0;
    bool valid = false;
    bool seen = false;
};

struct DependentVisualState {
    Rect rect;
    float opacity = 1.0f;
    float scale = 1.0f;
    bool seen = false;
};

template <typename Map>
inline void markEntriesUnseen(Map& entries) {
    for (auto& item : entries) {
        item.second.seen = false;
    }
}

template <typename Map, typename OnRemove>
inline void releaseUnseenEntries(Map& entries, OnRemove&& onRemove) {
    for (auto item = entries.begin(); item != entries.end(); ) {
        if (!item->second.seen) {
            onRemove(item->second);
            item = entries.erase(item);
        } else {
            ++item;
        }
    }
}

class InstanceStore {
    void*& bindingSlot(const Element& element, std::size_t slot) const {
        auto &bindings = element.runtimeBindings;
        const auto epoch = bindingEpoch();
        if (bindings.epoch != epoch) {
            bindings.entries.fill(nullptr);
            bindings.epoch = epoch;
        }
        return bindings.entries[slot];
    }

    // Slot zero always belongs to the instance for this element's kind.
    // A lookup before the first update must neither create an instance
    // nor mark an old one seen. Invalidation follows the same epoch as bind().
    template<class Map>
    const typename Map::mapped_type* findVisual(const Element& e, const Map& instances) const {
        if (const auto* slot = bindingSlot(e, 0))
            return static_cast<const typename Map::mapped_type*>(slot);
        const auto it = instances.find(e.id);
        return it == instances.end() ? nullptr : &it->second;
    }

public:
    const RectInstance* findRect(const Element& e) const { return findVisual(e, rects); }
    const PolygonInstance* findPolygon(const Element& e) const { return findVisual(e, polygons); }
    const TextInstance* findText(const Element& e) const { return findVisual(e, texts); }
    const ImageInstance* findImage(const Element& e) const { return findVisual(e, images); }
    const ShaderToyInstance* findShaderToy(const Element& e) const { return findVisual(e, shaderToys); }
    const LayoutInstance* findLayout(const Element& e) const { return findVisual(e, layouts); }

    template <class Map> typename Map::mapped_type &bind(const Element &element, std::size_t slot, Map &map) {
        auto *&pointer = bindingSlot(element, slot);
        if (!pointer)
            pointer = &map.try_emplace(element.id).first->second;
        auto &instance = *static_cast<typename Map::mapped_type *>(pointer);
        instance.seen = true;
        return instance;
    }

    RectInstance &rect(const Element &e) { return bind(e, 0, rects); }
    PolygonInstance &polygon(const Element &e) { return bind(e, 0, polygons); }
    TextInstance &text(const Element &e) { return bind(e, 0, texts); }
    ImageInstance &image(const Element &e) { return bind(e, 0, images); }
    ShaderToyInstance &shaderToy(const Element &e) { return bind(e, 0, shaderToys); }
    InteractionInstance &interaction(const Element &e) { return bind(e, 1, interactions); }
    InteractionVisualState interactionVisualState(const Element &e) {
        if (!e.interactive) return {};
        const auto &state = interaction(e).state;
        return {state.hover, state.pressed};
    }
    DirtyKeyInstance &dirtyKey(const Element &e) { return bind(e, 2, dirtyKeys); }
    LayoutInstance &layout(const Element &e) { return bind(e, 0, layouts); }
    PaintBoundsInstance &paintBoundsFor(const Element &e) { return bind(e, 3, paintBounds); }

    std::uint64_t bindingEpoch() const {
        // A moved-from store receives a fresh identity on its next use.
        if (!bindingEpoch_)
            bindingEpoch_ = std::make_unique<std::uint64_t>(nextBindingEpoch());
        return *bindingEpoch_;
    }

    // After pruning, static subtrees may never visit paintBoundsFor again.
    // Rebind surviving entries on the first render without inserting or
    // marking them seen. Const hit tests only read the existing binding.
    const PaintBoundsInstance *findPaintBounds(const Element &e) {
        auto*& slot = bindingSlot(e, 3);
        if (!slot) {
            const auto it = paintBounds.find(e.id);
            if (it == paintBounds.end()) return nullptr;
            slot = &it->second;
        }
        return static_cast<const PaintBoundsInstance*>(slot);
    }

    const PaintBoundsInstance *findPaintBounds(const Element &e) const {
        if (const auto* slot = bindingSlot(e, 3))
            return static_cast<const PaintBoundsInstance*>(slot);
        const auto it = paintBounds.find(e.id);
        return it == paintBounds.end() ? nullptr : &it->second;
    }
    std::uint64_t geometryRevision = 1;
    const std::vector<std::size_t> *childCandidates(const Element &e, const Rect &region, bool point,
                                                    bool blockedOnly = false) const {
        if (e.orderedChildren.size() < 64)
            return nullptr;
        // A full-coverage paint has no candidates to reject. Avoid building
        // an index during every full repaint/recomposition of a clipped page.
        if (!point) {
            const auto *parent = findPaintBounds(e);
            if (parent && parent->hasSubtree) {
                const auto &b = parent->subtree;
                if (region.x <= b.x && region.y <= b.y && region.x + region.width >= b.x + b.width &&
                    region.y + region.height >= b.y + b.height)
                    return nullptr;
            }
        }
        if (!e.childSpatialIndex)
            e.childSpatialIndex = std::make_unique<SpatialIndex>();
        auto &index = *e.childSpatialIndex;
        if (index.epoch != bindingEpoch() || index.geometry != geometryRevision) {
            std::vector<Rect> bounds;
            bounds.reserve(e.orderedChildren.size());
            index.allBlocked = true;
            for (const auto *c : e.orderedChildren) {
                const auto *b = findPaintBounds(*c);
                if (!b)
                    return nullptr;
                Rect r = b->hitSubtree;
                if (b->hasSubtree) {
                    const auto p = b->subtree;
                    const auto x = std::min(r.x, p.x), y = std::min(r.y, p.y);
                    r = {x, y, std::max(r.x + r.width, p.x + p.width) - x,
                         std::max(r.y + r.height, p.y + p.height) - y};
                }
                if (!std::isfinite(r.x) || !std::isfinite(r.y) || !std::isfinite(r.width) || !std::isfinite(r.height))
                    return nullptr;
                bounds.push_back(r);
                index.allBlocked = index.allBlocked && c->subtreeBlocksRetainedLayer;
            }
            index.rebuild(bounds);
            index.epoch = bindingEpoch();
            index.geometry = geometryRevision;
        }
        if (blockedOnly && !index.allBlocked)
            return nullptr;
        return &index.query(region, point);
    }

    RectInstance &rect(const std::string &id) {
        RectInstance &instance = rects.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    PolygonInstance &polygon(const std::string &id) {
        PolygonInstance &instance = polygons.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    TextInstance &text(const std::string &id) {
        TextInstance &instance = texts.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    ImageInstance &image(const std::string &id) {
        ImageInstance &instance = images.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    ShaderToyInstance &shaderToy(const std::string &id) {
        ShaderToyInstance &instance = shaderToys.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    InteractionInstance &interaction(const std::string &id) {
        InteractionInstance &instance = interactions.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    DirtyKeyInstance &dirtyKey(const std::string &id) {
        DirtyKeyInstance &instance = dirtyKeys.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    LayoutInstance &layout(const std::string &id) {
        LayoutInstance &instance = layouts.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    ScrollStateInstance &scrollState(const std::string &id) {
        ScrollStateInstance &instance = scrollStates.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    SliderStateInstance &sliderState(const std::string &id) {
        SliderStateInstance &instance = sliderStates.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    TimerInstance &timer(const std::string &id) { return timers.try_emplace(id).first->second; }

    RetainedLayerInstance &retainedLayer(const std::string &id) {
        RetainedLayerInstance &instance = retainedLayers.try_emplace(id).first->second;
        instance.seen = true;
        return instance;
    }

    bool hoverBlend(const std::string &id, float &value) const {
        const auto rect = rects.find(id);
        if (rect != rects.end()) {
            value = rect->second.hoverBlend.value();
            return true;
        }
        const auto polygon = polygons.find(id);
        if (polygon != polygons.end()) {
            value = polygon->second.hoverBlend.value();
            return true;
        }
        return false;
    }

    bool pressBlend(const std::string& id, float& value, LayoutRect& frame) const {
        const auto rect = rects.find(id);
        if (rect != rects.end()) {
            value = rect->second.pressBlend.value();
            frame = rect->second.frame.value();
            return true;
        }
        const auto polygon = polygons.find(id);
        if (polygon != polygons.end()) {
            value = polygon->second.pressBlend.value();
            frame = polygon->second.frame.value();
            return true;
        }
        return false;
    }

    RenderTransform renderTransform(const Element& element,
                                    float dpiScale,
                                    const RenderTransform& inherited) const {
        RenderTransform result = inherited;

        if (element.kind == ElementKind::Row ||
            element.kind == ElementKind::Column ||
            element.kind == ElementKind::Stack ||
            element.kind == ElementKind::Flow) {
            if (const auto* layout = findLayout(element)) {
                const Transform local = layout->transform.value();
                const float opacity = layout->opacity.value();
                if (!isIdentityTransform(local) || !closeEnough(opacity, 1.0f)) {
                    const Transform scaled = scaleTransform(local, dpiScale);
                    result = appendRenderMatrix(
                        result,
                        matrixForTransform(toPixelRect(element.frame, dpiScale), scaled));
                    result.opacity *= opacity;
                }
            }
        }

        if (!element.hoverOpacitySourceId.empty()) {
            float hover = 0.0f;
            if (hoverBlend(element.hoverOpacitySourceId, hover)) {
                hover = std::clamp(hover, 0.0f, 1.0f);
                result.opacity *= lerpValue(
                    element.hoverHiddenOpacity,
                    element.hoverVisibleOpacity,
                    hover);
            } else {
                result.opacity *= element.hoverHiddenOpacity;
            }
        }

        if (!element.visualStateSourceId.empty()) {
            float press = 0.0f;
            LayoutRect sourceFrame;
            if (pressBlend(element.visualStateSourceId, press, sourceFrame)) {
                const float scale = 1.0f - (1.0f - element.pressedScale) * press;
                if (std::fabs(scale - 1.0f) > 0.0001f) {
                    result = appendRenderMatrix(
                        result,
                        matrixForScaleAround(toPixelRect(sourceFrame, dpiScale), scale));
                }
            }
        }
        return result;
    }

    void markInstancesUnseen() {
        markEntriesUnseen(rects);
        markEntriesUnseen(polygons);
        markEntriesUnseen(texts);
        markEntriesUnseen(images);
        markEntriesUnseen(shaderToys);
        markEntriesUnseen(interactions);
        markEntriesUnseen(dirtyKeys);
        markEntriesUnseen(layouts);
        markEntriesUnseen(scrollStates);
        markEntriesUnseen(sliderStates);
        markEntriesUnseen(paintBounds);
        markEntriesUnseen(retainedLayers);
    }

    void releaseUnseenInstances() {
        *ensureBindingEpoch() = nextBindingEpoch();
        auto releasePrimitive = [](auto& instance) {
            if (instance.initialized) {
                instance.primitive->destroy();
                instance.initialized = false;
            }
        };
        auto noop = [](auto&) {};
        releaseUnseenEntries(rects, releasePrimitive);
        releaseUnseenEntries(polygons, releasePrimitive);
        releaseUnseenEntries(texts, releasePrimitive);
        releaseUnseenEntries(images, releasePrimitive);
        releaseUnseenEntries(shaderToys, releasePrimitive);
        releaseUnseenEntries(interactions, noop);
        releaseUnseenEntries(dirtyKeys, noop);
        releaseUnseenEntries(layouts, noop);
        releaseUnseenEntries(scrollStates, noop);
        releaseUnseenEntries(sliderStates, noop);
        releaseUnseenEntries(paintBounds, noop);
        // Retained layers are only marked as seen while the renderer walks the
        // current tree. Releasing them here would discard every layer before
        // that walk whenever composition changes the element structure.
    }

    void releaseUnseenRetainedLayers() {
        auto releaseLayer = [](RetainedLayerInstance& instance) {
            core::render::RenderBackend* renderBackend = core::render::activeRenderBackend();
            if (renderBackend != nullptr && instance.handle != nullptr) {
                renderBackend->destroyLayer(instance.handle);
            }
            instance.handle = nullptr;
            instance.valid = false;
        };
        releaseUnseenEntries(retainedLayers, releaseLayer);
    }

    void markTimersUnseen() {
        markEntriesUnseen(timers);
    }

    void releaseUnseenTimers() {
        releaseUnseenEntries(timers, [](TimerInstance&) {});
    }

    void releaseGraphicsResources(bool releaseCachedImageTextures) {
        auto releasePrimitive = [](auto& entries) {
            for (auto& item : entries) {
                if (item.second.initialized) {
                    item.second.primitive->destroy();
                    item.second.initialized = false;
                }
            }
        };
        releasePrimitive(rects);
        releasePrimitive(polygons);
        releasePrimitive(texts);
        releasePrimitive(images);
        releasePrimitive(shaderToys);

        if (releaseCachedImageTextures) {
            ImagePrimitive::releaseCachedTextures();
        }
        core::render::RenderBackend* renderBackend = core::render::activeRenderBackend();
        if (renderBackend != nullptr) {
            for (auto& item : retainedLayers) {
                if (item.second.handle != nullptr) {
                    renderBackend->destroyLayer(item.second.handle);
                    item.second.handle = nullptr;
                }
                item.second.valid = false;
            }
        }
    }

    void clear() {
        *ensureBindingEpoch() = nextBindingEpoch();
        rects.clear();
        polygons.clear();
        texts.clear();
        images.clear();
        shaderToys.clear();
        interactions.clear();
        dirtyKeys.clear();
        layouts.clear();
        scrollStates.clear();
        sliderStates.clear();
        timers.clear();
        dependentVisualStates.clear();
        paintBounds.clear();
        retainedLayers.clear();
    }

  private:
    static std::uint64_t nextBindingEpoch() {
        static std::atomic<std::uint64_t> next{0};
        return ++next;
    }
    std::uint64_t *ensureBindingEpoch() const {
        bindingEpoch();
        return bindingEpoch_.get();
    }
    mutable std::unique_ptr<std::uint64_t> bindingEpoch_ = std::make_unique<std::uint64_t>(nextBindingEpoch());

  public:
    std::unordered_map<std::string, RectInstance> rects;
    std::unordered_map<std::string, PolygonInstance> polygons;
    std::unordered_map<std::string, TextInstance> texts;
    std::unordered_map<std::string, ImageInstance> images;
    std::unordered_map<std::string, ShaderToyInstance> shaderToys;
    std::unordered_map<std::string, InteractionInstance> interactions;
    std::unordered_map<std::string, DirtyKeyInstance> dirtyKeys;
    std::unordered_map<std::string, LayoutInstance> layouts;
    std::unordered_map<std::string, ScrollStateInstance> scrollStates;
    std::unordered_map<std::string, SliderStateInstance> sliderStates;
    std::unordered_map<std::string, TimerInstance> timers;
    std::unordered_map<std::string, DependentVisualState> dependentVisualStates;
    std::unordered_map<std::string, PaintBoundsInstance> paintBounds;
    std::unordered_map<std::string, RetainedLayerInstance> retainedLayers;
};

} // namespace core::dsl::runtime
