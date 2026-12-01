#pragma once

#include "components/stage.h"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

#if defined(SHOWCASE_HAS_SERIAL)
#include "modules/serial/serial.h"
#endif

namespace evolution {

struct ServicesPage {
    std::shared_ptr<std::atomic<int>> progress = std::make_shared<std::atomic<int>>(0);
    std::vector<std::string> log;
    int generation = 0;
    std::string current = "尚未提交任务";
    std::string json = "{\n  \"project\": {\"name\": \"EUI-NEO\", \"version\": \"0.6.6\"},\n  \"channels\": 32,\n  \"ready\": true\n}";
    std::string parsed = "点击解析，读取 /project/name 和 /project/version。";
    std::string port = "COM3";
#if defined(SHOWCASE_HAS_SERIAL)
    core::serial::SerialPort serial;
#endif

    void append(std::string entry) {
        log.insert(log.begin(), std::move(entry));
        if (log.size() > 7) {
            log.pop_back();
        }
    }

    void start(int milliseconds) {
        const int request = ++generation;
        const auto value = std::make_shared<std::atomic<int>>(0);
        progress = value;
        append("启动 #" + std::to_string(request) + " / " + std::to_string(milliseconds) + " ms");
        current = "任务 #" + std::to_string(request) + " 处理中";
        app::async::restart("evolution.work",
            [value, milliseconds, request](const core::async::CancelToken& token) {
                for (int i = 1; i <= 40; ++i) {
                    if (token.canceled()) {
                        return std::string("取消");
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds / 40));
                    value->store(i * 100 / 40);
                    app::requestUpdate();
                }
                return "结果 #" + std::to_string(request) + " 已提交到 UI";
            },
            [this, request](const core::async::Result<std::string>& result) {
                current = result.ok ? result.value : result.error;
                append("完成 #" + std::to_string(request) + "：只有当前代结果生效");
            });
    }

    void network() {
        append("发起真实 GitHub Release 查询");
        app::async::restart("evolution.network",
            [](const core::async::CancelToken& token) {
                std::string response;
                if (!eui::network::downloadUrlToString("https://api.github.com/repos/sudoevolve/EUI-NEO/releases/latest", response, &token)) {
                    return app::async::failure<std::string>("网络请求失败，请检查网络；本地演示不受影响。");
                }
                eui::json::Document document;
                if (!document.parse(response)) {
                    return app::async::failure<std::string>("服务器响应不是有效 JSON。");
                }
                return app::async::success("GitHub 最新正式版本：" + document.stringAt("/tag_name"));
            },
            [this](const core::async::Result<std::string>& result) {
                presenter().notice = result.ok ? result.value : result.error;
                append(presenter().notice);
            });
    }

    void fileDialog(int mode) {
        eui::platform::FileDialogOptions options;
        options.defaultFileName = "eui-showcase.json";
        options.allowedExtensions = {"json"};
        const auto result = mode == 0 ? eui::platform::saveFileDialog(options) :
                            mode == 1 ? eui::platform::openFileDialog(options) :
                                        eui::platform::selectDirectoryDialog();
        if (!result.selected()) {
            presenter().notice = result.error.empty() ? "系统对话框已取消。" : result.error;
            return;
        }
        if (mode == 0) {
            std::ofstream output(std::filesystem::u8path(result.paths.front()), std::ios::binary);
            output << json;
            presenter().notice = output ? "JSON 已保存：" + result.paths.front() : "写入失败。";
        } else if (mode == 1) {
            std::ifstream input(std::filesystem::u8path(result.paths.front()), std::ios::binary);
            if (input) {
                json.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
                presenter().notice = "已读取 JSON：" + result.paths.front();
            } else {
                presenter().notice = "读取失败。";
            }
        } else {
            presenter().notice = "目录：" + result.paths.front();
        }
    }

    void compose(eui::Ui& ui, float width, float height) {
        const float left = (width - 20) * .52f;
        const float right = width - left - 20;
        ui.row("services.columns")
            .size(width, height)
            .gap(20)
            .content([&] {
                panel(ui, "services.async", left, height, [&] {
                    section(ui, "services.async.header", "旧请求，不能覆盖新结果。", "本地示例任务使用真实后台线程、取消标记和 UI 回调。", left - 44);
                    components::progress(ui, "services.progress")
                        .size(left - 44, 14)
                        .theme(theme())
                        .value(progress->load() / 100.f)
                        .build();
                    text(ui, "services.current", current, left - 44, 38, 19, cyan());
                    ui.row("services.async.actions")
                        .size(left - 44, 42)
                        .gap(10)
                        .content([&] {
                            button(ui, "services.slow", "慢任务 / 4 s", (left - 64) * .5f, [this] {
                                start(4000);
                            });
                            button(ui, "services.fast", "新任务替代 / 1 s", (left - 64) * .5f, [this] {
                                start(1000);
                            }, true);
                        })
                        .build();
                    ui.row("services.async.more")
                        .size(left - 44, 40)
                        .gap(10)
                        .content([&] {
                            button(ui, "services.cancel", "取消当前任务", (left - 64) * .5f, [this] {
                                core::async::cancel("evolution.work");
                                current = "当前任务已取消";
                                append("发出取消，旧回调不再提交。");
                            });
                            button(ui, "services.network", "真实网络请求", (left - 64) * .5f, [this] {
                                network();
                            }, false, 0xf0ac);
                        })
                        .build();
                    text(ui, "services.log.header", "REQUEST LOG", left - 44, 28, 12, muted());
                    for (std::size_t i = 0; i < log.size(); ++i) {
                        text(ui, "services.log." + std::to_string(i), log[i], left - 44, 26, 13, i ? muted() : theme().text);
                    }
                    code(ui, "services.async.code", "async::restart(key, work, then);\n// work: CancelToken\n// then: current Result<T>", left - 44, 100);
                });

                panel(ui, "services.json", right, height, [&] {
                    section(ui, "services.json.heading", "接上桌面与设备。", "JSON、原生文件对话框和可选串口模块。", right - 44);
                    components::input(ui, "services.json.editor")
                        .size(right - 44, 180)
                        .theme(theme())
                        .multiline()
                        .scrollbar()
                        .value(json)
                        .accessibleName("JSON 示例编辑器")
                        .onChange([this](const std::string& value) {
                            json = value;
                        })
                        .build();
                    ui.row("services.json.actions")
                        .size(right - 44, 40)
                        .gap(10)
                        .content([&] {
                            button(ui, "services.parse", "解析 JSON", 126, [this] {
                                eui::json::Document document;
                                if (document.parse(json)) {
                                    parsed = document.stringAt("/project/name") + " / " + document.stringAt("/project/version");
                                } else {
                                    parsed = "解析失败 / byte " + std::to_string(document.error().offset) + " / " + document.error().message;
                                }
                            }, true);
                            button(ui, "services.save", "保存", 80, [this] {
                                fileDialog(0);
                            });
                            button(ui, "services.open", "打开", 80, [this] {
                                fileDialog(1);
                            });
                            button(ui, "services.directory", "目录", 80, [this] {
                                fileDialog(2);
                            });
                        })
                        .build();
                    paragraph(ui, "services.parsed", parsed, right - 44, 68, 15, cyan());
#if defined(SHOWCASE_HAS_SERIAL)
                    ui.row("services.serial")
                        .size(right - 44, 40)
                        .gap(10)
                        .content([&] {
                            components::input(ui, "services.port")
                                .size(right - 204, 40)
                                .theme(theme())
                                .value(port)
                                .accessibleName("串口设备路径")
                                .onChange([this](const std::string& value) {
                                    port = value;
                                })
                                .build();
                            button(ui, "services.serial.open", serial.isOpen() ? "关闭串口" : "尝试打开串口", 150, [this] {
                                if (serial.isOpen()) {
                                    serial.close();
                                    presenter().notice = "串口已关闭。";
                                } else {
                                    const auto result = serial.open(port.c_str(), 115200);
                                    presenter().notice = result.ok ? "串口已打开；本演示不发送数据。" :
                                        "打开失败 / OpenError " + std::to_string(static_cast<int>(result.error)) + "。失败句柄已回收。";
                                }
                            });
                        })
                        .build();
#endif
                    paragraph(ui, "services.serial.note", "没有串口设备时可展示真实错误处理，不模拟连接成功。选择保存路径之后，由应用负责写入文件。",
                              right - 44, 78, 14, muted());
                });
            })
            .build();
    }
};

} // namespace evolution
