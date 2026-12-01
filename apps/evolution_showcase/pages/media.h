#pragma once

#include "components/stage.h"

namespace evolution {

struct MediaPage {
    std::shared_ptr<eui::ImageStream> stream = std::make_shared<eui::ImageStream>(2);
    eui::audio::Player audio;
    int mode = 0;
    bool running = false;
    bool shaderPlaying = false;
    float tone = .4f;
    std::uint64_t sequence = 0;
    std::string audioStatus = "先加载音频，再播放。支持 MP3 / WAV / FLAC / OGG。";

    void generateFrame() {
        constexpr unsigned int w = 640;
        constexpr unsigned int h = 360;
        constexpr unsigned int stride = w * 4 + 32;
        auto pixels = std::make_shared<std::vector<std::uint8_t>>(stride * h);
        const double t = sequence / 30.0;
        for (unsigned int y = 0; y < h; ++y) {
            for (unsigned int x = 0; x < w; ++x) {
                const double u = x / static_cast<double>(w);
                const double v = y / static_cast<double>(h);
                const double wave = .5 + .5 * std::sin(u * 12 + v * 7 + t * 2);
                const double glow = std::exp(-std::pow(v - .5 - .2 * std::sin(u * 9 + t), 2) * 100);
                const auto i = y * stride + x * 4;
                (*pixels)[i] = static_cast<std::uint8_t>(20 + 90 * wave + 95 * glow);
                (*pixels)[i + 1] = static_cast<std::uint8_t>(35 + 130 * glow + 50 * u);
                (*pixels)[i + 2] = static_cast<std::uint8_t>(80 + 130 * wave);
                (*pixels)[i + 3] = 255;
            }
        }
        stream->submit({pixels, w, h, stride, eui::ImagePixelFormat::RGBA8, ++sequence});
    }

    void compose(eui::Ui& ui, float width, float height) {
        if (!sequence) {
            generateFrame();
        }
        const float canvasHeight = std::max(220.f, height - 258);
        ui.column("media.page")
            .size(width, height)
            .gap(16)
            .content([&] {
                ui.row("media.toolbar")
                    .size(width, 42)
                    .gap(12)
                    .content([&] {
                        components::segmented(ui, "media.mode")
                            .size(width - 300, 42)
                            .theme(theme())
                            .items({"CPU 图像流 / stride RGBA", "GPU Shader / mainImage"})
                            .selected(mode)
                            .onChange([this](int value) {
                                mode = value;
                                running = false;
                                shaderPlaying = false;
                            })
                            .build();
                        button(ui, "media.play", (mode == 0 ? running : shaderPlaying) ? "暂停画面" : "启动画面", 140, [this] {
                            if (mode == 0) {
                                running = !running;
                            } else {
                                shaderPlaying = !shaderPlaying;
                            }
                        }, true, 0xf04b);
                        button(ui, "media.frame", "单步帧", 136, [this] {
                            generateFrame();
                        }, false, 0xf051);
                    })
                    .build();

                ui.stack("media.canvas")
                    .size(width, canvasHeight)
                    .clip()
                    .content([&] {
                        ui.rect("media.canvas.bg")
                            .fill()
                            .color("#09101E")
                            .radius(16)
                            .build();
                        if (mode == 0) {
                            ui.image("media.stream")
                                .size(width, canvasHeight)
                                .radius(16)
                                .contain()
                                .stream(stream)
                                .build();
                            if (!running) {
                                ui.text("media.paused")
                                    .position(28, 30)
                                    .size(width - 56, 56)
                                    .text("已保留最后一帧 · 点击启动，或单步提交")
                                    .fontSize(24)
                                    .color("#A5F3FC")
                                    .wrap()
                                    .build();
                            }
                        } else {
                            eui::ShaderToyGraph graph;
                            graph.addPass("image", resource("assets/shaders/evolution/ribbons.frag"),
                                          resource("assets/shaders/evolution/ribbons.frag.spv"));
                            graph.setUniform("uTone", tone);
                            ui.shadertoy("media.shader")
                                .size(width, canvasHeight)
                                .graph(std::move(graph))
                                .radius(16)
                                .resolutionScale(.85f)
                                .paused(!shaderPlaying)
                                .onCompileError([](const eui::ShaderToyError& error) {
                                    presenter().notice = error.message;
                                })
                                .build();
                        }
                        ui.text("media.canvas.label")
                            .position(24, canvasHeight - 40)
                            .size(width - 48, 28)
                            .text(mode == 0 ? "LOCAL GENERATED SOURCE  /  Frame " + std::to_string(sequence) : "LIVE GLSL  /  uTone = " + number(tone, 2))
                            .fontSize(14)
                            .color("#FFFFFF")
                            .build();
                    })
                    .build();

                ui.row("media.parameter")
                    .size(width, 32)
                    .gap(20)
                    .content([&] {
                        text(ui, "media.uniform.label", "Shader 色彩参数", 150, 32, 15, theme().text);
                        components::slider(ui, "media.uniform")
                            .size(width - 400, 32)
                            .theme(theme())
                            .value(tone)
                            .onChange([this](float value) {
                                tone = value;
                            })
                            .build();
                        badge(ui, "media.label", "NO CAMERA / 本地生成", 210);
                    })
                    .build();

                ui.row("media.audio.controls")
                    .size(width, 40)
                    .gap(10)
                    .content([&] {
                        button(ui, "media.audio.load", "加载本地音频", 150, [this] {
                            eui::platform::FileDialogOptions options;
                            options.allowedExtensions = {"mp3", "wav", "flac", "ogg"};
                            const auto result = eui::platform::openFileDialog(options);
                            if (result.selected()) {
                                audioStatus = audio.load(result.paths.front()) ? "音频已加载" : audio.error();
                            }
                        }, false, 0xf07c);
                        button(ui, "media.audio.bundled", "加载示例配乐", 148, [this] {
                            audioStatus = audio.load(resource("assets/music/Les Gordon - IKB (Audio).mp3")) ? "示例配乐已加载" : audio.error();
                        });
                        button(ui, "media.audio.play", audio.playing() ? "暂停音频" : "播放音频", 128, [this] {
                            const bool ok = audio.playing() ? audio.pause() : audio.play();
                            if (!ok) {
                                audioStatus = audio.error();
                            }
                        }, true, 0xf001);
                        button(ui, "media.audio.stop", "停止", 84, [this] {
                            audio.stop();
                        });
                        components::slider(ui, "media.audio.seek")
                            .size(std::max(100.f, width - 686), 40)
                            .theme(theme())
                            .range(0, static_cast<float>(std::max(1., audio.durationSeconds())))
                            .value(static_cast<float>(audio.positionSeconds()))
                            .onChange([this](float value) {
                                audio.seek(value);
                            })
                            .build();
                        text(ui, "media.audio.time", number(audio.positionSeconds(), 0) + " s", 80, 40, 16, cyan());
                    })
                    .build();
                text(ui, "media.audio.status", audioStatus, width, 28, 14, muted());
            })
            .build();

        if (running && mode == 0) {
            ui.stack("media.frame.clock")
                .size(0, 0)
                .onTimer(1.f / 30, [this] {
                    generateFrame();
                })
                .build();
        }
        if (audio.playing()) {
            ui.stack("media.audio.clock")
                .size(0, 0)
                .onTimer(.1f, [] {})
                .build();
        }
    }

    void pause() {
        running = false;
        shaderPlaying = false;
        if (audio.playing()) {
            audio.pause();
        }
    }
};

} // namespace evolution
