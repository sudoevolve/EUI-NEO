#pragma once

#include "components/stage.h"

namespace evolution {

struct SensorRow {
    int id;
    std::string sensor;
    std::string status;
    double value;
};

struct DataPage {
    std::shared_ptr<std::vector<SensorRow>> rows;
    std::string filter;
    std::vector<std::string> selected;
    int lastRow = -1;
    int view = 0;
    bool playing = false;
    bool showPeaks = true;
    std::shared_ptr<std::vector<float>> samples;
    std::uint64_t revision = 0;

    void prepare() {
        if (rows) {
            return;
        }
        rows = std::make_shared<std::vector<SensorRow>>();
        rows->reserve(100000);
        for (int i = 0; i < 100000; ++i) {
            char name[32];
            std::snprintf(name, sizeof(name), "Sensor %02d", i % 32);
            rows->push_back({i, name, i % 17 == 0 ? "Warning" : "Healthy", 24 + 7 * std::sin(i * .127)});
        }
        samples = std::make_shared<std::vector<float>>(100000);
        updateSignal();
    }

    void updateSignal() {
        ++revision;
        for (std::size_t i = 0; i < samples->size(); ++i) {
            const float t = i * .001f + revision * .12f;
            (*samples)[i] = .72f * std::sin(t) + .18f * std::cos(t * 4.3f);
            if (showPeaks && (i + revision * 120) % 20000 == 0) {
                (*samples)[i] = 1.1f;
            }
        }
    }

    void compose(eui::Ui& ui, float width, float height) {
        prepare();
        ui.column("data")
            .size(width, height)
            .gap(18)
            .content([&] {
                components::segmented(ui, "data.view")
                    .size(width, 40)
                    .theme(theme())
                    .items({"虚拟业务表格", "核心 lineChart / 十万采样点"})
                    .selected(view)
                    .onChange([this](int value) {
                        view = value;
                        playing = false;
                    })
                    .build();
                ui.row("data.metrics")
                    .size(width, 86)
                    .gap(20)
                    .content([&] {
                        metric(ui, "data.total", "100,000", "实际业务对象", width * .3f);
                        metric(ui, "data.selected", std::to_string(selected.size()), "选中业务 key", width * .25f, "#A99BFF");
                        metric(ui, "data.source", lastRow < 0 ? "—" : std::to_string(lastRow), "最近点击的原始行索引", width * .35f, "#FDBA74");
                    })
                    .build();

                ui.row("data.toolbar")
                    .size(width, 44)
                    .gap(12)
                    .content([&] {
                        components::input(ui, "data.filter")
                            .size(width - 306, 44)
                            .theme(theme())
                            .placeholder("搜索全部列，例如 Sensor 07 或 Warning")
                            .accessibleName("筛选十万行表格")
                            .value(filter)
                            .onChange([this](const std::string& value) {
                                filter = value;
                            })
                            .build();

                        button(ui, "data.warning", "仅看告警", 134, [this] {
                            filter = "Warning";
                        }, false, 0xf071);
                        button(ui, "data.clear", "清除筛选", 148, [this] {
                            filter.clear();
                        }, false, 0xf0b0);
                    })
                    .build();

                std::vector<components::DataTableColumn<SensorRow>> columns{
                    {"ID", [](const SensorRow& row) {
                        return std::to_string(row.id);
                    }},
                    {"SOURCE", [](const SensorRow& row) {
                        return row.sensor;
                    }},
                    {"STATUS", [](const SensorRow& row) {
                        return row.status;
                    }},
                    {"VALUE / °C", [](const SensorRow& row) {
                        return number(row.value, 3);
                    }}
                };

                if (view == 0) {
                    components::dataTable(ui, "data.table")
                        .size(width, height - 276)
                        .theme(theme())
                        .data(rows, std::move(columns), 0)
                        .rowKey([this](std::size_t index) {
                            return "sensor-record-" + std::to_string((*rows)[index].id);
                        })
                        .rowHeight(42)
                        .columnWidths({110, width * .34f, width * .25f, width * .25f})
                        .minColumnWidth(84)
                        .filter(filter)
                        .numericSort()
                        .selectionMode(components::DataTableSelectionMode::Multiple)
                        .selectedKeys(selected)
                        .onSelectionChange([this](const auto& keys) {
                            selected = keys;
                        })
                        .onRowClick([this](std::size_t index) {
                            lastRow = static_cast<int>(index);
                        })
                        .build();
                } else {
                    components::lineChart(ui, "data.signal")
                        .size(width, height - 330)
                        .theme(theme())
                        .title("100,000 samples / peak-preserving downsampling")
                        .data(samples, revision)
                        .realtime()
                        .range(-1.2f, 1.2f)
                        .build();
                    ui.row("data.signal.actions")
                        .size(width, 40)
                        .gap(12)
                        .content([&] {
                            button(ui, "data.signal.play", playing ? "暂停信号" : "启动本地生成信号", 210, [this] {
                                playing = !playing;
                            }, true, 0xf04b);
                            button(ui, "data.signal.peaks", showPeaks ? "单点脉冲：开" : "单点脉冲：关", 150, [this] {
                                showPeaks = !showPeaks;
                                updateSignal();
                            });
                        })
                        .build();
                    if (playing) {
                        ui.stack("data.signal.clock")
                            .size(0, 0)
                            .onTimer(.05f, [this] {
                                updateSignal();
                            })
                            .build();
                    }
                }

                paragraph(ui, "data.instructions", view == 0 ? "点击表头排序  ·  拖动列边界调整宽度  ·  Ctrl / Shift 多选  ·  筛选和排序后，选择仍跟随原始业务记录。" :
                          "竖线是人为加入的 5 个单点脉冲，用于检验降采样保留尖峰；播放时随信号移动，可单独关闭。",
                          width, 34, 15, muted());
            })
            .build();
    }
};

} // namespace evolution
