#include "core/render/opengl/opengl_backend.h"

#include "core/window/window_backend.h"

#include <glad/glad.h>

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace core::render::opengl {

namespace {

struct TextAtlasTexture {
    GLuint texture = 0;
    int width = 0;
    int height = 0;
    int channels = 0;
    std::uint64_t generation = 0;
};

struct TextRenderResources {
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint shaderProgram = 0;
    GLint windowSizeLocation = -1;
    GLint grayTextureLocation = -1;
    GLint colorTextureLocation = -1;
    TextAtlasTexture gray;
    TextAtlasTexture color;
};

std::unordered_map<window::ContextKey, TextRenderResources>& textResourcesByContext() {
    static std::unordered_map<window::ContextKey, TextRenderResources> resourcesByContext;
    return resourcesByContext;
}

TextRenderResources& textResources() {
    return textResourcesByContext()[window::currentContextKey()];
}

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void destroyAtlasTexture(TextAtlasTexture& atlas) {
    if (atlas.texture != 0) {
        glDeleteTextures(1, &atlas.texture);
    }
    atlas = {};
}

void destroyTextRenderResources(TextRenderResources& resources) {
    if (resources.vbo != 0) {
        glDeleteBuffers(1, &resources.vbo);
    }
    if (resources.vao != 0) {
        glDeleteVertexArrays(1, &resources.vao);
    }
    if (resources.shaderProgram != 0) {
        glDeleteProgram(resources.shaderProgram);
    }
    destroyAtlasTexture(resources.gray);
    destroyAtlasTexture(resources.color);
    resources = {};
}

bool ensureTextRenderResources(TextRenderResources& resources) {
    if (resources.shaderProgram != 0 && resources.vao != 0 && resources.vbo != 0) {
        return true;
    }

    const char *vertexSource = R"(#version 330 core

layout(location = 0) in vec4 corners[4];
layout(location = 4) in vec3 shape;
layout(location = 5) in vec4 aColor;

out vec2 vUv;
out float vColored;
out vec4 vColor;
flat out vec3 vShape;

uniform vec2 uWindowSize;

void main() {
    const int indices[6] = int[6](0, 1, 2, 0, 2, 3);
    int i = indices[gl_VertexID];
    vec2 aPos = corners[i].xy;
    vUv = corners[i].zw;
    vColored = shape[min(i, 2)];
    vShape = shape;
    vColor = aColor;
    vec2 ndc = vec2((aPos.x / uWindowSize.x) * 2.0 - 1.0,
                    1.0 - (aPos.y / uWindowSize.y) * 2.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
})";
    const char *fragmentSource = R"(#version 330 core

in vec2 vUv;
in float vColored;
in vec4 vColor;
flat in vec3 vShape;
out vec4 outColor;

uniform sampler2D uGrayAtlas;
uniform sampler2D uColorAtlas;

uniform vec2 uWindowSize;

void main() {
    if (vShape.x < 0.0) {
        float radius = -1.0 - vShape.x;
        vec2 q = abs(vUv) - vShape.yz + radius;
        float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;
        float edge = max(fwidth(d), 0.75);
        float alpha = 1.0 - smoothstep(-edge, edge, d);
        if (alpha <= 0.0) discard;
        outColor = vec4(vColor.rgb, vColor.a * alpha);
        return;
    }
    if (vColored > 0.5) {
        vec4 sampleColor = texture(uColorAtlas, vUv);
        if (sampleColor.a <= 0.0) {
            discard;
        }
        outColor = sampleColor * vColor.a;
    } else {
        float alpha = texture(uGrayAtlas, vUv).r;
        if (alpha <= 0.0) {
            discard;
        }
        outColor = vec4(vColor.rgb, vColor.a * alpha);
    }
})";

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0) {
        if (vertexShader != 0) {
            glDeleteShader(vertexShader);
        }
        if (fragmentShader != 0) {
            glDeleteShader(fragmentShader);
        }
        return false;
    }

    resources.shaderProgram = glCreateProgram();
    glAttachShader(resources.shaderProgram, vertexShader);
    glAttachShader(resources.shaderProgram, fragmentShader);
    glLinkProgram(resources.shaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint linked = 0;
    glGetProgramiv(resources.shaderProgram, GL_LINK_STATUS, &linked);
    if (!linked) {
        glDeleteProgram(resources.shaderProgram);
        resources.shaderProgram = 0;
        return false;
    }

    resources.windowSizeLocation = glGetUniformLocation(resources.shaderProgram, "uWindowSize");
    resources.grayTextureLocation = glGetUniformLocation(resources.shaderProgram, "uGrayAtlas");
    resources.colorTextureLocation = glGetUniformLocation(resources.shaderProgram, "uColorAtlas");

    glGenVertexArrays(1, &resources.vao);
    glGenBuffers(1, &resources.vbo);
    glBindVertexArray(resources.vao);
    glBindBuffer(GL_ARRAY_BUFFER, resources.vbo);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    for (GLuint i = 0; i < 6; ++i) {
        const auto offset = i == 5 ? offsetof(TextQuad, color) : i * sizeof(float) * 4;
        glVertexAttribPointer(i, i == 4 ? 3 : 4, i == 5 ? GL_UNSIGNED_BYTE : GL_FLOAT,
                              i == 5 ? GL_TRUE : GL_FALSE, sizeof(TextQuad), reinterpret_cast<void*>(offset));
        glEnableVertexAttribArray(i);
        glVertexAttribDivisor(i, 1);
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return resources.shaderProgram != 0 && resources.vao != 0 && resources.vbo != 0;
}

bool ensureAtlasTexture(TextAtlasTexture& texture, const TextAtlasPageData& page) {
    if (page.pixels == nullptr || page.width <= 0 || page.height <= 0 || page.channels <= 0) {
        return false;
    }

    const bool recreate = texture.texture == 0 ||
                          texture.width != page.width ||
                          texture.height != page.height ||
                          texture.channels != page.channels;
    if (!recreate && texture.generation == page.generation) {
        return true;
    }

    if (recreate) {
        destroyAtlasTexture(texture);
        glGenTextures(1, &texture.texture);
        texture.width = page.width;
        texture.height = page.height;
        texture.channels = page.channels;
    }

    glBindTexture(GL_TEXTURE_2D, texture.texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    const GLenum format = page.channels == 4 ? GL_RGBA : GL_RED;
    const GLint internalFormat = page.channels == 4 ? GL_RGBA8 : GL_R8;
    if (recreate) {
        glTexImage2D(GL_TEXTURE_2D,
                     0,
                     internalFormat,
                     page.width,
                     page.height,
                     0,
                     format,
                     GL_UNSIGNED_BYTE,
                     nullptr);
    }
    if (page.usedWidth > 0 && page.usedHeight > 0) {
        const std::size_t sourceStride = static_cast<std::size_t>(page.width) * page.channels;
        const std::size_t packedStride = static_cast<std::size_t>(page.usedWidth) * page.channels;
        std::vector<unsigned char> packedPixels(packedStride * static_cast<std::size_t>(page.usedHeight));
        for (int row = 0; row < page.usedHeight; ++row) {
            std::copy_n(page.pixels + static_cast<std::size_t>(row) * sourceStride,
                        packedStride,
                        packedPixels.data() + static_cast<std::size_t>(row) * packedStride);
        }
        glTexSubImage2D(GL_TEXTURE_2D,
                        0,
                        0,
                        0,
                        page.usedWidth,
                        page.usedHeight,
                        format,
                        GL_UNSIGNED_BYTE,
                        packedPixels.data());
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    texture.generation = page.generation;
    return texture.texture != 0;
}

} // namespace

void OpenGLRenderBackend::flushTextBatch() {
    if (textQuads_.empty()) {
        return;
    }

    TextRenderResources& resources = textResources();
    if (textBatchWindowWidth_ <= 0 || textBatchWindowHeight_ <= 0 ||
        !ensureTextRenderResources(resources) ||
        resources.gray.texture == 0) {
        textQuads_.clear();
        textBatchWindowWidth_ = 0;
        textBatchWindowHeight_ = 0;
        return;
    }

    setStandardAlphaBlend();
    useProgram(resources.shaderProgram);
    glUniform2f(resources.windowSizeLocation,
                static_cast<float>(textBatchWindowWidth_),
                static_cast<float>(textBatchWindowHeight_));
    glUniform1i(resources.grayTextureLocation, 0);
    glUniform1i(resources.colorTextureLocation, 1);
    activeTextureUnit(0);
    bindTexture2D(resources.gray.texture);
    activeTextureUnit(1);
    bindTexture2D(resources.color.texture != 0 ? resources.color.texture : resources.gray.texture);
    activeTextureUnit(0);
    bindVertexArray(resources.vao);
    bindArrayBuffer(resources.vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(textQuads_.size() * sizeof(TextQuad)),
                 textQuads_.data(),
                 GL_DYNAMIC_DRAW);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(textQuads_.size()));
    auto& stats = core::render::currentRenderFrameStats();
    ++stats.textBatchFlushes;
    stats.textBatchUploadBytes += static_cast<std::uint64_t>(textQuads_.size() * sizeof(TextQuad));
    invalidateBackdropCapture();
    textQuads_.clear();
    textBatchWindowWidth_ = 0;
    textBatchWindowHeight_ = 0;
}

void OpenGLRenderBackend::drawText(const TextDrawCommand& command, int windowWidth, int windowHeight) {
    if (command.vertices == nullptr || command.vertexFloatCount == 0 || windowWidth <= 0 || windowHeight <= 0) {
        return;
    }
    if (!roundedRectBatchVertices_.empty()) {
        flushRoundedRectBatch();
    }

    TextRenderResources& resources = textResources();
    const bool hadResources = resources.shaderProgram != 0 && resources.vao != 0 && resources.vbo != 0;
    const bool grayAtlasUpload =
        command.grayAtlas.pixels != nullptr &&
        command.grayAtlas.width > 0 &&
        command.grayAtlas.height > 0 &&
        command.grayAtlas.channels > 0 &&
        (resources.gray.texture == 0 ||
         resources.gray.width != command.grayAtlas.width ||
         resources.gray.height != command.grayAtlas.height ||
         resources.gray.channels != command.grayAtlas.channels ||
         resources.gray.generation != command.grayAtlas.generation);
    const bool colorAtlasUpload =
        command.colorAtlas.pixels != nullptr &&
        command.colorAtlas.width > 0 &&
        command.colorAtlas.height > 0 &&
        command.colorAtlas.channels > 0 &&
        (resources.color.texture == 0 ||
         resources.color.width != command.colorAtlas.width ||
         resources.color.height != command.colorAtlas.height ||
         resources.color.channels != command.colorAtlas.channels ||
         resources.color.generation != command.colorAtlas.generation);
    if ((grayAtlasUpload || colorAtlasUpload) && !textQuads_.empty()) {
        flushTextBatch();
    }
    if (!ensureTextRenderResources(resources) ||
        !ensureAtlasTexture(resources.gray, command.grayAtlas)) {
        return;
    }
    if (command.colorAtlas.pixels != nullptr && command.colorAtlas.width > 0 && command.colorAtlas.height > 0) {
        ensureAtlasTexture(resources.color, command.colorAtlas);
    }
    if (!hadResources || grayAtlasUpload || colorAtlasUpload) {
        resetStateCache();
    }

    const bool atlasChanged = !textQuads_.empty() &&
        (textBatchGrayGeneration_ != command.grayAtlas.generation ||
         textBatchColorGeneration_ != command.colorAtlas.generation);
    const bool targetChanged = !textQuads_.empty() &&
        (textBatchWindowWidth_ != windowWidth || textBatchWindowHeight_ != windowHeight);
    if (atlasChanged || targetChanged) {
        flushTextBatch();
    }
    for (std::size_t i = 0; i + 3 <= command.vertexFloatCount / 5;) {
        if (textQuads_.size() == textPageQuads) flushTextBatch();
        if (textQuads_.empty()) {
            textBatchWindowWidth_ = windowWidth;
            textBatchWindowHeight_ = windowHeight;
            textBatchGrayGeneration_ = command.grayAtlas.generation;
            textBatchColorGeneration_ = command.colorAtlas.generation;
        }
        i += textQuads_.emplace_back().glyph(command.vertices + i * 5, command.vertexFloatCount / 5 - i, command.color);
    }
    currentRenderFrameStats().textBatchVertices += command.vertexFloatCount / 15 * 3;
}

void OpenGLRenderBackend::releaseTextResources() {
    flushRoundedRectBatch();
    auto& resourcesByContext = textResourcesByContext();
    const auto current = window::currentContextKey();
    const auto item = resourcesByContext.find(current);
    if (item != resourcesByContext.end()) {
        destroyTextRenderResources(item->second);
        resourcesByContext.erase(item);
    }
    resetStateCache();
}

} // namespace core::render::opengl
