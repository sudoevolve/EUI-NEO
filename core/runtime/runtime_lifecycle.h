#pragma once

namespace core::dsl {

inline bool Runtime::initialize() {
    return true;
}

inline bool Runtime::initialize(core::window::Handle window) {
    hasWindow_ = window != nullptr;
    core::window::installInputCallbacks(window);
    return true;
}

template <typename ComposeFn>
inline void Runtime::compose(const std::string& pageId, float logicalWidth, float logicalHeight, ComposeFn&& composeFn) {
    focusComposePending_ = false;
    composeRequested_ = false;
    focusChangedSinceCompose_ = false;
    changedRoots_.clear();
    const Screen screen{logicalWidth, logicalHeight};
    {
        struct Reset { Ui& ui; ~Reset() { ui.recycled_.reset(); } } reset{ui_};
        if (ui_.index_.size() >= 32 && ui_.pageId_ == pageId) {
            ui_.recycled_.emplace().blocks.reserve(ui_.index_.size());
        }
        ui_.begin(pageId);
        ui_.setFocusedId(focusedId_);
        ui_.setFocusVisible(focusVisible_);
        pageReads_ = std::make_shared<eui::detail::SignalObserver>();
        if (hasWindow_) pageReads_->wake = core::platform::requestFrame;
        eui::detail::SignalReads reads(pageReads_);
        composeFn(ui_, screen);
    }
    if (!ui_.inspector_.enabled) ui_.inspector_ = {};
    if (ui_.inspector_.active) composeInspector(screen);
    finishComposition(screen, nullptr, elementStructure_);
}

template <typename ComposeFn>
inline bool Runtime::recomposeRoot(const std::string& id, ComposeFn&& children) {
    Element* root = ui_.find(id);
    const auto& roots = ui_.orderedRoots();
    if (!root || std::find(roots.begin(), roots.end(), root) == roots.end() ||
        !ui_.stack_.empty() || (root->kind != ElementKind::Stack && root->kind != ElementKind::Row &&
        root->kind != ElementKind::Column && root->kind != ElementKind::Flow)) return false;
    const auto previous = collectElementStructure(root);
    forEachElement(*root, [&](const Element& e) {
        if (&e != root) {
            ui_.index_.erase(e.id);
            if (ui_.inspector_.enabled) ui_.inspector_.boundaries.erase(e.id);
        }
    });
    root->orderedChildren.clear();
    root->children.clear();
    ui_.frame_ = std::make_shared<int>(0);
    auto found = ui_.reactiveRoots_.find(root->id);
    // Build the region in its original scope, finish focus/layout at page
    // scope, then return to the caller's scope (also on exceptions).
    struct Restore {
        Ui& ui;
        std::vector<std::string> scopes = ui.scopeStack_;
        std::string prefix = ui.idPrefix_;
        ~Restore() {
            ui.scopeStack_ = std::move(scopes);
            ui.idPrefix_ = std::move(prefix);
        }
    } restore{ui_};
    auto reads = pageReads_;
    {
        if (found != ui_.reactiveRoots_.end()) {
            auto& region = found->second;
            reads = region.observer = std::make_shared<eui::detail::SignalObserver>();
            if (hasWindow_) reads->wake = core::platform::requestFrame;
            ui_.scopeStack_ = region.scopes;
            ui_.rebuildIdPrefix();
        }
        eui::detail::SignalReads track(reads);
        LayoutBuilder(ui_, root).content([&] { children(ui_, Screen{logicalWidth_, logicalHeight_}); });
    }
    if (!ui_.scopeStack_.empty()) {
        ui_.scopeStack_.clear();
        ui_.rebuildIdPrefix();
    }
    finishComposition({logicalWidth_, logicalHeight_}, root, previous);
    return true;
}

inline bool Runtime::signalsChanged() const {
    if (pageReads_ && pageReads_->dirty) return true;
    for (const auto& entry : ui_.reactiveRoots_) if (entry.second.observer->dirty) return true;
    return false;
}

inline bool Runtime::applyRootUpdate() {
    auto pending = std::exchange(ui_.pendingRoot_, {});
    if (ui_.inspector_.active || pending.conflict || focusComposePending_ || focusChangedSinceCompose_ ||
        !ui_.focusRequest_.empty()) return false;
    if (pageReads_ && pageReads_->dirty) {
        // Explicit requests promise that all affected page content is in this root.
        if (!pending.children) return false;
        pageReads_->dirty = false;
    }
    bool applied = false;
    if (pending.children) {
        if (!recomposeRoot(pending.id, pending.children)) return false;
        applied = true;
    }
    for (const auto& entry : ui_.reactiveRoots_) {
        if (!entry.second.observer->dirty) continue;
        if (!recomposeRoot(entry.first, [&](Ui& ui, const Screen&) { entry.second.compose(ui); })) return false;
        applied = true;
    }
    return applied;
}

inline void Runtime::finishComposition(const Screen& screen, Element* changed,
                                       const std::vector<runtime::ElementSnapshot>& previousStructure) {
    const float logicalWidth = screen.width, logicalHeight = screen.height;
    // end() can replace the focus ring in a different root.
    bool global = !changed || !ui_.generatedFocusRingOwner_.empty() || focusVisible_ || focusComposePending_ ||
                  logicalWidth_ != logicalWidth || logicalHeight_ != logicalHeight;
    ui_.end();
    ui_.layoutRoots(logicalWidth, logicalHeight, global ? nullptr : changed);
    const auto composedFocus = focusedId_;
    synchronizeFocusScope();
    if (!ui_.focusRequest_.empty()) {
        const auto request = std::move(ui_.focusRequest_);
        ui_.focusRequest_.clear();
        const auto order = focusOrder();
        // A component's public id may refer to a layout around its interactive field.
        const auto firstTabStop = [&](const auto& self, const Element& node) -> const Element* {
            if (node.focusable && std::find(order.begin(), order.end(), node.id) != order.end()) return &node;
            for (const auto& child : node.children)
                if (const auto* match = self(self, *child)) return match;
            return nullptr;
        };
        if (const auto* target = ui_.find(request))
            if (const auto* match = firstTabStop(firstTabStop, *target)) setFocusedId(match->id);
    }
    if (focusedId_ != composedFocus) {
        // 焦点依赖的内容在本次 compose 中仍看到旧焦点；保留下一轮组合请求，直到实际执行。
        focusComposePending_ = true;
        global = true;
        ui_.end();
        ui_.layout(screen);
    }
    const bool structureChanged = !matchesStructure(changed, previousStructure);
    if (structureChanged || (changed && global)) elementStructure_ = collectElementStructure();
    syncScrollStateBindings();
    for (const std::string& scope : ui_.consumeReleasedStateScopes()) {
        const std::string childPrefix = scope + ".";
        if (focusedId_ == scope || focusedId_.rfind(childPrefix, 0) == 0) {
            focusedId_.clear();
            ui_.setFocusedId(focusedId_);
        }
    }
    if (!focusedId_.empty() && (!ui_.find(focusedId_) || isElementInDisabledTree(focusedId_))) {
        setFocusedId({});
    }

    if (structureChanged || (changed && global)) {
        paintRequested_ = true;
        fullPaintRequested_ = true;
        pruneInstancesRequested_ = true;
    }

    if (logicalWidth_ != logicalWidth || logicalHeight_ != logicalHeight) {
        paintRequested_ = true;
        fullPaintRequested_ = true;
    }
    fullTreeUpdateRequested_ |= global || structureChanged;
    if (changed) {
        hoverTargetCacheValid_ = false;
        changedRoots_.push_back(changed);
        paintRequested_ = true;
    }
    logicalWidth_ = logicalWidth;
    logicalHeight_ = logicalHeight;
}

inline bool Runtime::update(core::window::Handle window, float deltaSeconds, float pointerScale, float dpiScale, bool inputEnabled) {
    ++updateFrameToken_;
    if (updateFrameToken_ == 0) {
        ++updateFrameToken_;
    }
    if (inputEnabled) {
        core::window::pollTouchInput(window, pointerScale);
    } else {
        cancelInput(window);
        touchScrollMoved_ = false;
        touchScrollDistance_ = 0.0;
    }
    std::vector<std::uint64_t> pointerSequences;
    std::vector<std::uint64_t> gestureSequences;
    std::vector<PointerEvent> pointerEvents = consumePointerEvents(window, pointerScale, &pointerSequences);
    std::vector<KeyEvent> keyEvents = consumeKeyEvents(window);
    TextInputEvent textInputEvent = consumeTextInput(window);
    ScrollEvent scrollEvent = consumeScrollInput(window);
    std::vector<GestureEvent> gestureEvents = consumeGestureInput(window, pointerScale, &gestureSequences);
    std::vector<FileDropEvent> fileDropEvents = consumeFileDropInput(window, pointerScale);
    composeRequested_ = focusComposePending_;
    auto& inspector = ui_.inspector_;
    bool inspecting = inspector.active;
    if (inputEnabled && inspector.enabled) {
        for (const auto& key : keyEvents) {
            if (key.action != KeyAction::Press) continue;
            if (key.key == InputKey::F12 || (inspector.active && key.key == InputKey::Escape)) {
                inspector.active = !inspector.active;
                inspector.locked = false;
                inspector.path.clear();
                inspector.feedback.clear();
                inspecting = composeRequested_ = true;
                requestFullPaint();
            }
        }
        if (inspector.active) {
            // Allow browsing viewports without dispatching application wheel actions
            // (such as changing a stepper value) or scrolling through the panel.
            if (scrollEvent.active()) {
                const auto& cursor = pointerEvents.back();
                const auto* panel = ui_.find(inspector.overlayId + ".panel");
                if (!panel || !toPixelRect(panel->frame, dpiScale).contains(cursor.x, cursor.y)) {
                    const auto id = hitTestScrollable(cursor, dpiScale);
                    const auto* viewport = id.empty() ? nullptr : ui_.find(id);
                    if (viewport && !viewport->scrollStateId.empty()) {
                        updateScroll(scrollEvent, id, dpiScale);
                        hoverTargetCacheValid_ = false;
                    }
                }
            }
            for (const auto& event : pointerEvents) inspectPointer(event, dpiScale, window);
        }
    }
    if (inspecting) {
        // Preserve keyboard focus and never send picker clicks to the application.
        for (auto& event : pointerEvents) {
            event = {};
            event.action = PointerAction::Cancel;
            event.x = event.y = -1000000;
        }
        keyEvents.clear();
        textInputEvent = {};
        scrollEvent = {};
        gestureEvents.clear();
        fileDropEvents.clear();
    }
    for (const PointerEvent& event : pointerEvents) {
        if (event.touch && event.isPress(PointerButton::Left)) {
            touchScrollMoved_ = false;
            touchScrollDistance_ = 0.0;
        }
    }
    if (scrollEvent.pixelX != 0.0 || scrollEvent.pixelY != 0.0) {
        touchScrollDistance_ += std::hypot(scrollEvent.pixelX, scrollEvent.pixelY);
        touchScrollMoved_ = touchScrollDistance_ >= 6.0 * (dpiScale > 0.0f ? dpiScale : 1.0f);
    }
    if (!inputEnabled) {
        for (PointerEvent& event : pointerEvents) {
            event.x = -1000000.0;
            event.y = -1000000.0;
            event.deltaX = 0.0;
            event.deltaY = 0.0;
            event.modifiers = {};
        }
        keyEvents.clear();
        textInputEvent = {};
        scrollEvent = {};
    }
    animating_ = false;
    wantsHandCursor_ = false;
    if (pruneInstancesRequested_) {
        instances_.markInstancesUnseen();
    }
    instances_.markTimersUnseen();
    if (ImagePrimitive::consumeRemoteImageReady()) {
        fullPaintRequested_ = true;
        paintRequested_ = true;
    }

    syncScrollStateBindings();
    if (scrollEvent.active()) {
        updateScroll(scrollEvent, hitTestScrollable(pointerEvents.back(), dpiScale), dpiScale);
        hoverTargetCacheValid_ = false;
    }
    updateScrollMotion(deltaSeconds);

    std::size_t pointerIndex = 0;
    std::size_t gestureIndex = 0;
    while (pointerIndex < pointerEvents.size() || gestureIndex < gestureEvents.size()) {
        if (gestureIndex < gestureEvents.size() &&
            (pointerIndex == pointerEvents.size() ||
             gestureSequences[gestureIndex] < pointerSequences[pointerIndex])) {
            const GestureEvent& event = gestureEvents[gestureIndex++];
            if (inputEnabled || event.phase == GesturePhase::Cancel) {
                updateGesture(event, dpiScale);
            }
            continue;
        }
        const PointerEvent& event = pointerEvents[pointerIndex];
        if (inputEnabled && event.action == PointerAction::Press) {
            setFocusVisible(false);
            dismissOutsidePress(hitTestInteractive(event, dpiScale));
        }
        if (event.isPress(PointerButton::Left)) {
            setFocusedId(hitTestFocusable(event, dpiScale));
        }
        const std::string hoverTargetId = resolveHoverTarget(event, dpiScale, inputEnabled);
        const float eventDeltaSeconds = pointerIndex + 1 == pointerEvents.size() ? deltaSeconds : 0.0f;
        updateElementTree(event, eventDeltaSeconds, dpiScale, hoverTargetId);
        ++pointerIndex;
    }
    for (const PointerEvent& event : pointerEvents) {
        if (event.touch && (event.action == PointerAction::Release || event.action == PointerAction::Cancel)) {
            touchScrollMoved_ = false;
            touchScrollDistance_ = 0.0;
            break;
        }
    }
    updateDependentVisualDirtyRegions(dpiScale);

    if (!keyEvents.empty()) {
        updateKeyInput(keyEvents);
    }
    if (textInputEvent.hasInput()) {
        updateTextInput(textInputEvent);
    }
    for (const FileDropEvent& event : fileDropEvents) {
        if (inputEnabled) {
            updateFileDrop(event, dpiScale);
        }
    }
    instances_.releaseUnseenTimers();
    updateImeCursorRect(window, dpiScale);
    applyCursor(window);

    promoteBackdropBlurDirtyRegions(dpiScale);
    if (pruneInstancesRequested_) {
        instances_.releaseUnseenInstances();
        pruneInstancesRequested_ = false;
    }
    fullTreeUpdateRequested_ = false;
    changedRoots_.clear();
    previousFrameAnimating_ = animating_;

    const bool result = paintRequested_;
    paintRequested_ = false;
    return result;
}

inline bool Runtime::isAnimating() const {
    return animating_ || focusComposePending_ || signalsChanged();
}

inline bool Runtime::composeRequested() const {
    return composeRequested_ || !ui_.pendingRoot_.id.empty() || signalsChanged();
}

inline bool Runtime::paintRequested() const {
    return paintRequested_;
}

inline void Runtime::requestFullPaint() {
    fullPaintRequested_ = true;
    paintRequested_ = true;
}

inline void Runtime::render(int windowWidth, int windowHeight, float dpiScale, const Color& clearColor) {
    core::render::RenderBackend* renderBackend = core::render::activeRenderBackend();
    if (renderBackend == nullptr) {
        return;
    }

    core::render::beginRenderFrameStats(windowWidth, windowHeight);
    ImagePrimitive::beginRenderFrame();
    core::render::RenderFrameStats& stats = core::render::currentRenderFrameStats();

    const bool hasRenderableContent = !ui_.roots().empty();
    const auto releasePrunedRetainedLayers = [&] {
        instances_.releaseUnseenRetainedLayers();
    };
    if (!hasRenderableContent) {
        ++stats.clearCalls;
        renderBackend->clear(clearColor);
        dirtyRects_.clear();
        fullPaintRequested_ = false;
        releasePrunedRetainedLayers();
        core::render::publishRenderFrameStats();
        return;
    }

    if (!renderBackend->ensureRenderCache(windowWidth, windowHeight)) {
        ++stats.clearCalls;
        renderBackend->clear(clearColor);
        ++stats.renderDirectPasses;
        RuntimeRenderer(ui_, instances_).renderDirect(
            *renderBackend, windowWidth, windowHeight, dpiScale);
        dirtyRects_.clear();
        fullPaintRequested_ = false;
        releasePrunedRetainedLayers();
        core::render::publishRenderFrameStats();
        return;
    }
    stats.usedRenderCache = true;
    if (renderCacheDpiScale_ != dpiScale) {
        fullPaintRequested_ = true;
        renderCacheDpiScale_ = dpiScale;
    }
    if (renderBackend->renderCacheWasRecreated()) {
        fullPaintRequested_ = true;
        stats.renderCacheRecreated = true;
    }

    if (!fullPaintRequested_ && dirtyRects_.empty()) {
        renderBackend->blitRenderCache(windowWidth, windowHeight, core::render::RenderCacheBlitMode::Existing);
        releasePrunedRetainedLayers();
        core::render::publishRenderFrameStats();
        return;
    }

    stats.fullPaint = fullPaintRequested_;
    const std::vector<Rect> dirtyRects = fullPaintRequested_
        ? std::vector<Rect>{}
        : core::dsl::resolveDirtyRects(dirtyRects_, windowWidth, windowHeight, dpiScale);
    if (!fullPaintRequested_ && dirtyRects.empty()) {
        dirtyRects_.clear();
        renderBackend->blitRenderCache(windowWidth, windowHeight, core::render::RenderCacheBlitMode::Existing);
        releasePrunedRetainedLayers();
        core::render::publishRenderFrameStats();
        return;
    }
    stats.dirtyRectCount = static_cast<int>(dirtyRects.size());
    for (const Rect& dirty : dirtyRects) {
        const float width = std::max(0.0f, dirty.width);
        const float height = std::max(0.0f, dirty.height);
        stats.dirtyPixels += static_cast<std::uint64_t>(width * height);
    }

    renderBackend->beginRenderCacheFrame(windowWidth, windowHeight, dirtyRects);

    if (fullPaintRequested_) {
        renderBackend->setScissor(false, {}, windowHeight);
        ++stats.clearCalls;
        renderBackend->clear(clearColor);
        ++stats.renderDirectPasses;
        RuntimeRenderer(ui_, instances_).renderDirect(
            *renderBackend, windowWidth, windowHeight, dpiScale);
    } else {
        for (const Rect& dirty : dirtyRects) {
            renderBackend->setScissor(true, dirty, windowHeight);
            ++stats.clearCalls;
            renderBackend->clear(clearColor);
            ++stats.renderDirectPasses;
            RuntimeRenderer(ui_, instances_).renderDirect(
                *renderBackend, windowWidth, windowHeight, dpiScale, &dirty);
        }
        renderBackend->setScissor(false, {}, windowHeight);
    }

    renderBackend->endRenderCacheFrame();
    renderBackend->blitRenderCache(windowWidth,
                                   windowHeight,
                                   fullPaintRequested_ ? core::render::RenderCacheBlitMode::Full
                                                       : core::render::RenderCacheBlitMode::Dirty,
                                   dirtyRects);
    const bool retainedLayerWarmupNeeded =
        stats.retainedLayerMisses > 0 && stats.retainedLayerRebuilds == 0;
    dirtyRects_.clear();
    fullPaintRequested_ = retainedLayerWarmupNeeded;
    paintRequested_ = retainedLayerWarmupNeeded;
    releasePrunedRetainedLayers();
    core::render::publishRenderFrameStats();
}

inline void Runtime::render(int windowWidth, int windowHeight, float dpiScale) {
    core::render::RenderBackend* renderBackend = core::render::activeRenderBackend();
    if (renderBackend == nullptr) {
        return;
    }

    ImagePrimitive::beginRenderFrame();

    RuntimeRenderer(ui_, instances_).renderDirect(
        *renderBackend, windowWidth, windowHeight, dpiScale);
    instances_.releaseUnseenRetainedLayers();
}

inline void Runtime::shutdown(bool releaseCachedImageTextures) {
    ui_.inspector_ = {};
    pageReads_.reset();
    hasWindow_ = false;
    focusScopes_.clear();
    focusComposePending_ = false;
    focusVisible_ = false;
    ui_.setFocusVisible(false);
    releaseGraphicsResources(releaseCachedImageTextures);
    instances_.clear();
    elementStructure_.clear();
    hoverTargetCacheValid_ = false;
    capturedId_.clear();
    gestureTargetId_.clear();
    // 元素与回调也可能持有外部 GPU 资源，不能留到设备销毁后的 Runtime 析构。
    ui_.begin();
    ui_.end();
    ui_.clearState();
    keyEventHandler_ = {};
}

inline void Runtime::releaseGraphicsResources(bool releaseCachedImageTextures) {
    instances_.releaseGraphicsResources(releaseCachedImageTextures);
    destroyCursors();
    fullPaintRequested_ = true;
    paintRequested_ = true;
}

inline void Runtime::applyCursor(core::window::Handle window) {
    if (!arrowCursor_) {
        arrowCursor_ = core::window::createStandardCursor(core::window::CursorType::Arrow);
    }
    if (!handCursor_) {
        handCursor_ = core::window::createStandardCursor(core::window::CursorType::Hand);
    }

    core::window::CursorHandle target = wantsHandCursor_ && handCursor_ ? handCursor_ : arrowCursor_;
    if (target != currentCursor_) {
        core::window::setCursor(window, target);
        currentCursor_ = target;
    }
}

inline void Runtime::destroyCursors() {
    if (arrowCursor_) {
        core::window::destroyCursor(arrowCursor_);
        arrowCursor_ = nullptr;
    }
    if (handCursor_) {
        core::window::destroyCursor(handCursor_);
        handCursor_ = nullptr;
    }
    currentCursor_ = nullptr;
}

} // namespace core::dsl
