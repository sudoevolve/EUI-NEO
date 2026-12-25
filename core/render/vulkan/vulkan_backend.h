#pragma once

#include "core/render/render_backend.h"
#include "core/render/render_types.h"

#include <vulkan/vulkan.h>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace core::render::vulkan {

class VulkanRenderBackend final : public RenderBackend {
public:
    explicit VulkanRenderBackend(core::window::Handle window, RenderBackend* shareBackend = nullptr, bool transparent = false);
    ~VulkanRenderBackend() override;

    VulkanRenderBackend(const VulkanRenderBackend&) = delete;
    VulkanRenderBackend& operator=(const VulkanRenderBackend&) = delete;

    bool initialize() override;
    bool valid() const override;
    GpuDeviceInfo gpuDeviceInfo() const override;
    bool acceptsGpuImage(const GpuImage& image) override;
    TextureHandle createGpuTexture(const std::shared_ptr<const GpuImage>& image) override;
    void makeCurrent() override;
    void beginFrame(const RenderSurface& surface) override;
    void present() override;
    bool ensureRenderCache(int width, int height) override;
    bool renderCacheWasRecreated() const override;
    void releaseRenderCache() override;
    void beginRenderCacheFrame(int width,
                               int height,
                               const std::vector<core::Rect>& repaintRects = {}) override;
    void endRenderCacheFrame() override;
    void blitRenderCache(int width,
                         int height,
                         RenderCacheBlitMode mode = RenderCacheBlitMode::Full,
                         const std::vector<core::Rect>& dirtyRects = {}) override;
    void clear(const core::Color& color) override;
    void setScissor(bool enabled, const core::Rect& rect, int framebufferHeight) override;
    void prepareBackdropBlur(const core::Rect& bounds, float blur, int windowWidth, int windowHeight) override;
    void drawRoundedRect(const RoundedRectDrawCommand& command, int windowWidth, int windowHeight) override;
    void drawPolygon(const PolygonDrawCommand& command, int windowWidth, int windowHeight) override;
    void drawText(const TextDrawCommand& command, int windowWidth, int windowHeight) override;
    TextureHandle createTexture(const unsigned char* pixels, int width, int height) override;
    bool updateTexture(TextureHandle handle, const unsigned char* pixels, int width, int height) override;
    TextureHandle createDynamicTexture(const ImageFrame& frame) override;
    bool updateDynamicTexture(TextureHandle handle, const ImageFrame& frame) override;
    void destroyTexture(TextureHandle handle) override;
    void drawTexture(TextureHandle handle,
                     const float* vertices,
                     std::size_t vertexFloatCount,
                     const core::Color& tint,
                     const core::Rect& rect,
                     float radius,
                     float blur,
                     int windowWidth,
                     int windowHeight) override;
    LayerHandle createLayer(int width, int height) override;
    bool resizeLayer(LayerHandle layer, int width, int height) override;
    void destroyLayer(LayerHandle layer) override;
    bool beginLayerFrame(LayerHandle layer, int width, int height) override;
    void endLayerFrame() override;
    TextureHandle layerTexture(LayerHandle layer) override;
    void drawLayerTexture(TextureHandle handle,
                          const float* vertices,
                          std::size_t vertexFloatCount,
                          const core::Rect& rect,
                          int windowWidth,
                          int windowHeight) override;
    ShaderToyHandle createShaderToy(const ShaderToyGraph& graph, ShaderToyError* error) override;
    TextureHandle renderShaderToy(ShaderToyHandle handle,
                                  const ShaderToyGraph& graph,
                                  int width,
                                  int height,
                                  const ShaderToyFrameData& frame,
                                  bool paused,
                                  bool reset,
                                  ShaderToyError* error) override;
    void destroyShaderToy(ShaderToyHandle handle) override;
    bool readShaderToyPixel(ShaderToyHandle handle, float* rgba) override;
    bool readShaderToyPixels(ShaderToyHandle handle,
                             float* rgba,
                             std::size_t floatCount) override;

private:
    struct ShaderToyResource;
    enum class TextureKind {
        Rgba,
        Video,
    };

    struct TextureResource {
        TextureKind kind = TextureKind::Rgba;
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        VkSampler sampler = VK_NULL_HANDLE;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
        VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
        VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
        VkFormat format = VK_FORMAT_UNDEFINED;
        int width = 0;
        int height = 0;
        int channels = 0;
        std::uint64_t generation = 0;
        std::shared_ptr<const GpuImage> externalImage;
    };

    struct VideoTextureResource final : TextureResource {
        TextureResource plane1;
        TextureResource plane2;
        ImagePixelFormat pixelFormat = ImagePixelFormat::NV12;
        ImageColorSpace colorSpace = ImageColorSpace::BT709;
        ImageColorRange colorRange = ImageColorRange::Limited;
    };

    struct LayerResource {
        TextureResource texture;
        VkFramebuffer framebuffer = VK_NULL_HANDLE;
        VkExtent2D extent{};
    };

    enum class RenderTarget {
        Swapchain,
        RenderCache,
        Layer
    };

    struct MappedBuffer {
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        void* mapped = nullptr;
        std::size_t capacity = 0;
        std::size_t used = 0;
    };

    struct UploadArena {
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        void* mapped = nullptr;
        VkDeviceSize capacity = 0;
        VkDeviceSize used = 0;
        std::vector<VkBuffer> pendingBuffers;
        std::vector<VkDeviceMemory> pendingMemories;
    };

    struct RenderCacheHistoryEntry {
        std::uint64_t generation = 0;
        bool full = false;
        std::vector<core::Rect> rects;
    };

    bool createInstance();
    bool createSurface();
    bool pickDevice();
    bool createDevice();
    bool recreateSwapchain(const RenderSurface& surface);
    bool createSwapchainResources();
    void destroySwapchain();
    void destroy();
    void recordClearPass(const core::Color& color);
    void beginLoadPass();
    bool createTargetImage(TextureResource& texture,
                           int width,
                           int height,
                           VkFormat format,
                           VkImageUsageFlags usage);
    bool ensureTextureSampler(
        TextureResource& texture,
        VkSamplerAddressMode addressMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    bool ensureLayerResource(LayerResource& layer, int width, int height);
    void destroyLayerResource(LayerResource& layer);
    void releaseAllLayerFramebuffers();
    void releaseAllLayerResources();
    void destroyRenderCacheResources();
    void transitionRenderCacheImage(VkImageLayout newLayout);
    void transitionLayerImage(LayerResource& layer, VkImageLayout newLayout);
    bool ensureRenderCacheResolvePipeline();
    bool ensureRenderCacheResolveDescriptor();
    void destroyRenderCacheResolvePipeline();
    void destroyRenderCacheResolveResources();
    bool drawRenderCacheResolve(int width, int height);
    std::vector<core::Rect> resolveRenderCacheBlitRects(int width,
                                                        int height,
                                                        RenderCacheBlitMode mode,
                                                        const std::vector<core::Rect>& dirtyRects);
    void recordRenderCacheBlitHistory(std::uint64_t generation, bool fullSync, const std::vector<core::Rect>& rects);
    void invalidateRenderCacheSync();
    void setPresentDirtyRects(const std::vector<core::Rect>& rects);
    VkExtent2D currentRenderExtent() const;
    VkRect2D currentRenderArea() const;
    VkFramebuffer currentFramebuffer() const;
    VkImage currentRenderImage() const;
    VkImageLayout currentRenderImageLayout() const;
    void setCurrentRenderImageLayout(VkImageLayout layout);
    VkCommandBuffer currentCommandBuffer() const;
    bool hasCurrentCommandBuffer() const;
    void endActiveRenderPass();
    bool applyDrawViewportAndScissor(int windowWidth, int windowHeight);
    void writeColor(float (&target)[4], const core::Color& color);
    VkShaderModule createShaderModule(VkDevice device, const std::uint32_t* code, std::size_t codeSize);
    void transitionImageLayout(VkCommandBuffer commandBuffer, VkImage image, VkImageLayout oldLayout,
                               VkImageLayout newLayout, VkPipelineStageFlags sourceStage = 0);
    bool updateShaderToyTexture(TextureResource& texture,
                                const unsigned char* pixels,
                                int width,
                                int height);
    bool uploadTexturePlane(TextureResource& texture,
                            const std::uint8_t* pixels,
                            int width,
                            int height,
                            std::uint32_t stride,
                            int bytesPerPixel,
                            VkFormat format);
    bool supportsVideoFormat(VkFormat format) const;
    VkRect2D clampScissor(const core::Rect& rect, int windowWidth, int windowHeight) const;
    bool ensureRoundedRectPipeline();
    bool ensureRoundedRectBatchPipeline();
    bool ensureRoundedRectBatchVertexBuffer(std::size_t vertexCount);
    bool appendRoundedRectBatch(const RoundedRectDrawCommand& command, int windowWidth, int windowHeight);
    void flushRoundedRectBatch();
    void flushTextBatch();
    bool ensurePolygonPipeline();
    bool ensurePolygonEdgeBuffer(std::size_t edgeCount);
    bool ensureBackdropResources(std::uint32_t width, std::uint32_t height);
    bool ensureBackdropDescriptor();
    void invalidateBackdropCapture();
    void initializeBackdropImageIfNeeded();
    bool ensurePrimitiveVertexBuffer(std::size_t vertexCount);
    bool ensureTextPipeline();
    bool textAtlasNeedsUpload(const TextAtlasPageData& page) const;
    bool ensureTextAtlas(const TextAtlasPageData& page);
    bool ensureTextDescriptor();
    bool ensureTextVertexBuffer(std::size_t byteCount);
    bool ensureImagePipeline(bool premultipliedAlpha = false);
    bool ensureImageDescriptor(TextureResource& texture);
    bool ensureImageVertexBuffer();
    bool allocateUploadRegion(VkDeviceSize size, VkBuffer& buffer, VkDeviceSize& offset, void*& mapped);
    bool createUploadBuffer(VkDeviceSize capacity);
    void destroyUploadBuffer();
    void destroyRoundedRectPipeline();
    void destroyRoundedRectBatchResources();
    void destroyPolygonPipeline();
    void destroyPolygonEdgeBuffer();
    void destroyBackdropResources();
    void destroyBackdropDescriptorPool();
    void destroyPrimitiveVertexBuffer();
    void destroyTextPipeline();
    void destroyTextResources();
    void destroyImagePipeline();
    void destroyImageResources();
    void destroyTextureResource(TextureResource& texture);
    void destroyVideoTextureResource(VideoTextureResource& texture);
    void releasePendingTextureDeletes();
    void releasePendingUploads();
    void destroyShaderToyResource(ShaderToyResource& toy);
    void releasePendingShaderToyPipelines();
    void releasePendingShaderToys();
    void releaseAllShaderToys();
    void transitionSwapchainImage(VkImageLayout newLayout);
    std::uint32_t findMemoryType(std::uint32_t filter, VkMemoryPropertyFlags properties) const;

    core::window::Handle window_ = nullptr;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    std::uint32_t graphicsFamily_ = 0;
    std::uint32_t presentFamily_ = 0;
    bool initialized_ = false;

    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    VkFormat swapchainFormat_ = VK_FORMAT_UNDEFINED;
    VkExtent2D swapchainExtent_{};
    std::vector<VkImage> swapchainImages_;
    std::vector<VkImageView> swapchainImageViews_;
    std::vector<VkImageLayout> swapchainImageLayouts_;
    VkRenderPass renderPass_ = VK_NULL_HANDLE;
    std::vector<VkFramebuffer> framebuffers_;
    VkCommandPool commandPool_ = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> commandBuffers_;
    VkSemaphore imageAvailable_ = VK_NULL_HANDLE;
    std::vector<VkSemaphore> renderFinishedSemaphores_;
    VkFence inFlight_ = VK_NULL_HANDLE;
    VkQueryPool timestampQueryPool_ = VK_NULL_HANDLE;
    bool timestampFrameActive_ = false;
    bool timestampResultAvailable_ = false;
    double timestampRenderMs_ = 0.0;
    std::uint32_t timestampValidBits_ = 0;
    float timestampPeriod_ = 0.0f;
    double frameFenceWaitMs_ = 0.0;
    double frameAcquireMs_ = 0.0;
    std::uint32_t currentImage_ = 0;
    bool frameActive_ = false;
    bool frameRecorded_ = false;
    bool renderPassActive_ = false;
    bool scissorEnabled_ = false;
    bool swapchainTransferSrcSupported_ = false;
    bool swapchainTransferDstSupported_ = false;
    bool incrementalPresentSupported_ = false;
    bool backdropReady_ = false;
    RenderTarget renderTarget_ = RenderTarget::Swapchain;
    RenderTarget previousLayerTarget_ = RenderTarget::Swapchain;
    LayerResource* activeLayer_ = nullptr;
    core::Rect scissorRect_{};
    core::Rect cacheRenderArea_{};
    core::Color clearColor_{0.0f, 0.0f, 0.0f, 1.0f};
    bool transparent_ = false;

    VkDescriptorSetLayout roundedRectDescriptorSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool roundedRectDescriptorPool_ = VK_NULL_HANDLE;
    VkDescriptorSet roundedRectDescriptorSet_ = VK_NULL_HANDLE;
    VkPipelineLayout roundedRectPipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline roundedRectPipeline_ = VK_NULL_HANDLE;
    VkPipelineLayout roundedRectBatchPipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline roundedRectBatchPipeline_ = VK_NULL_HANDLE;
    VkImage backdropImage_ = VK_NULL_HANDLE;
    VkDeviceMemory backdropImageMemory_ = VK_NULL_HANDLE;
    VkImageView backdropImageView_ = VK_NULL_HANDLE;
    VkSampler backdropSampler_ = VK_NULL_HANDLE;
    VkImageLayout backdropImageLayout_ = VK_IMAGE_LAYOUT_UNDEFINED;
    VkExtent2D backdropExtent_{};
    bool backdropCaptureValid_ = false;
    bool backdropCaptureUsable_ = false;
    std::int32_t backdropCaptureLeft_ = 0;
    std::int32_t backdropCaptureTop_ = 0;
    std::uint32_t backdropCaptureWidth_ = 0;
    std::uint32_t backdropCaptureHeight_ = 0;
    MappedBuffer primitiveVertices_;
    MappedBuffer roundedRectBatchVertices_;
    std::size_t roundedRectBatchStart_ = 0;
    std::size_t roundedRectBatchCount_ = 0;
    int roundedRectBatchWindowWidth_ = 0;
    int roundedRectBatchWindowHeight_ = 0;
    VkDescriptorSetLayout polygonDescriptorSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool polygonDescriptorPool_ = VK_NULL_HANDLE;
    VkDescriptorSet polygonDescriptorSet_ = VK_NULL_HANDLE;
    VkPipelineLayout polygonPipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline polygonPipeline_ = VK_NULL_HANDLE;
    MappedBuffer polygonEdges_;

    VkImage renderCacheImage_ = VK_NULL_HANDLE;
    VkDeviceMemory renderCacheMemory_ = VK_NULL_HANDLE;
    VkImageView renderCacheView_ = VK_NULL_HANDLE;
    VkFramebuffer renderCacheFramebuffer_ = VK_NULL_HANDLE;
    VkImageLayout renderCacheLayout_ = VK_IMAGE_LAYOUT_UNDEFINED;
    VkExtent2D renderCacheExtent_{};
    VkExtent2D renderCacheCapacity_{};
    bool renderCacheRecreated_ = false;
    bool renderingToCache_ = false;
    std::uint64_t renderCacheGeneration_ = 0;
    std::vector<std::uint64_t> swapchainImageCacheGenerations_;
    std::vector<RenderCacheHistoryEntry> renderCacheHistory_;
    std::vector<core::Rect> presentDirtyRects_;
    VkDescriptorSetLayout renderCacheResolveDescriptorSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool renderCacheResolveDescriptorPool_ = VK_NULL_HANDLE;
    VkDescriptorSet renderCacheResolveDescriptorSet_ = VK_NULL_HANDLE;
    VkPipelineLayout renderCacheResolvePipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline renderCacheResolvePipeline_ = VK_NULL_HANDLE;
    VkSampler renderCacheResolveSampler_ = VK_NULL_HANDLE;

    VkDescriptorSetLayout textDescriptorSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool textDescriptorPool_ = VK_NULL_HANDLE;
    VkDescriptorSet textDescriptorSet_ = VK_NULL_HANDLE;
    VkPipelineLayout textPipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline textPipeline_ = VK_NULL_HANDLE;
    TextureResource textGrayAtlas_;
    TextureResource textColorAtlas_;
    bool textDescriptorDirty_ = true;
    std::vector<MappedBuffer> textVertexBuffers_;
    std::size_t activeTextVertexBuffer_ = 0;
    std::size_t textBatchBuffer_ = 0;
    std::size_t textBatchStart_ = 0;
    std::size_t textBatchCount_ = 0;
    int textBatchWindowWidth_ = 0;
    int textBatchWindowHeight_ = 0;
    std::uint64_t textBatchGrayGeneration_ = 0;
    std::uint64_t textBatchColorGeneration_ = 0;
    VkDescriptorSetLayout imageDescriptorSetLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool imageDescriptorPool_ = VK_NULL_HANDLE;
    std::vector<VkDescriptorPool> imageDescriptorPools_;
    std::uint32_t imageDescriptorPoolUsed_ = 0;
    std::uint32_t imageDescriptorPoolCapacity_ = 0;
    VkPipelineLayout imagePipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline imagePipeline_ = VK_NULL_HANDLE;
    VkPipeline imagePremultipliedPipeline_ = VK_NULL_HANDLE;
    MappedBuffer imageVertices_;
    UploadArena uploadArena_;
    std::vector<TextureResource*> pendingTextureDeletes_;
    std::vector<LayerResource*> layers_;
    std::vector<ShaderToyResource*> shaderToys_;
    std::vector<VkPipeline> pendingShaderToyPipelineDeletes_;
    std::vector<ShaderToyResource*> pendingShaderToyDeletes_;

};

} // namespace core::render::vulkan
