#pragma once

#include "eui_neo.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>

namespace evolution {

struct Chapter {
    const char* name;
    const char* title;
    const char* subtitle;
    const char* versions;
    const char* cue;
    const char* api;
    unsigned int icon;
};

inline constexpr std::array<Chapter, 11> chapters{{
    {"总览", "从界面，到完整桌面应用。", "EUI-NEO  /  0.5.9 → 0.6.6", "08 RELEASES",
     "开场：点击功能版图进入任意章节。按 Ctrl+→ 顺序讲解，F1 显示提纲，F8 切换录制模式。",
     "C++17 · GLFW / SDL2 · OpenGL / Vulkan", 0xf0e7},
    {"桌面工作台", "像真正的桌面软件一样工作。", "布局、表单、菜单、弹层与草稿状态，组成完整工作流。", "0.6.5",
     "修改名称和采样率 → 打开下拉菜单 → 应用/撤销草稿 → 打开模态窗口 → Tab 导航 → 新建子窗口。",
     "Form · MenuBar · stackingContext · logicalWindowSize", 0xf390},
    {"十万行表格", "100,000 行，只呈现眼前所需。", "真实业务数据、稳定选择、排序筛选和可调整列宽。", "0.6.3 / 0.6.5",
     "搜索 Sensor 07 → 点击表头排序 → Ctrl 多选 / Shift 范围选择 → 拖动列宽 → 清除筛选，选择仍跟随业务 key。",
     "data(sharedData, revision) · rowKey · Multiple · filter", 0xf0ce},
    {"文本与输入", "让每一个字，都恰到好处。", "可控溢出、多行摘要、中文编辑、密码显示和撤销历史。", "0.6.0 / 0.6.3 / 0.6.6",
     "拖动宽度滑块比较三种 overflow → 编辑摘要 → 输入中文和 emoji → 切换密码可见性 → 在编辑器中 Ctrl+Z / Ctrl+Y。",
     "overflow · maxLines · password · undoByteBudget · HEX", 0xf031},
    {"长内容", "长文档和百万条记录，按需呈现。", "Markdown 视口构建、虚拟列表与可控滚动。", "0.6.0 / 0.6.2",
     "切换 Markdown / 百万记录 → 滚动和拖动滚动条 → 跳到中部或末尾 → 选中记录，观察索引与 offset。",
     "markdown.viewport · virtualList · controlled offset", 0xf15c},
    {"二维科学绘图", "从曲线，走向分析工具。", "科学坐标、热力图、极坐标、探针和矢量导出。", "0.6.5",
     "拖动曲线平移 → 滚轮缩放 → Shift 框选 → Ctrl 两次点击测距 → 隐藏序列 → 切换热力图/极坐标 → 导出 SVG。",
     "Plot · HeatmapPlot · PolarPlot · Data · PNG / SVG / PDF", 0xf201},
    {"三维与体数据", "数据，不止二维。", "曲面、空间曲线、等值面和体切片，直接嵌入 UI。", "0.6.5",
     "拖动旋转 / Shift 拖动平移 / 滚轮缩放 → 切换曲面、空间曲线、体切片、等值面 → 调整切片或阈值 → 导出。",
     "Plot3D · surface3D · VolumeData · volumeSlice · isosurface", 0xf1b2},
    {"触摸与窗口", "鼠标、键盘、触摸，同一套交互。", "拖动、缩放、旋转、触点捕获与原生窗口操作。", "0.6.1 / 0.6.2 / 0.6.4 / 0.6.5",
     "拖动画布卡片 → 滚轮缩放 → 用滑块旋转；有设备时做真实双指手势。鼠标操作后按 Tab，比较焦点反馈。打开独立窗口。",
     "onGesture · onDrag · PointerEvent · logicalWindowSize", 0xf256},
    {"多媒体", "画面、声音与 GPU 内容。", "动态图像流、着色器和音频时间轴，与普通 UI 一起组合。", "0.6.0 / 0.6.1 / 0.6.2",
     "启动本地生成图像流 → 暂停 → 切换 Shader → 调整色彩参数 → 加载配乐、播放、暂停与定位。图像是本地示例源，不是摄像头。",
     "ImageStream · ShaderToyGraph · audio::Player · GpuImage", 0xf144},
    {"异步与服务", "交互不停，工作继续。", "取消与重启、JSON、文件对话框、模块化接入。", "0.6.0 / 0.6.3 / 0.6.5",
     "启动慢任务 → 立即用新任务替代 → 检查只有新结果提交 → 取消任务 → 解析 JSON → 打开系统文件/目录对话框。",
     "async::restart · CancelToken · json::Document · platform", 0xf085},
    {"版本回顾", "丰富的能力，清晰的边界。", "逐版回顾更新、示例入口、平台条件和工程交付。", "0.5.9 → 0.6.6",
     "按版本回顾 → 展示 CMake 接入和 API 注释 → 说明 SDK、双窗口/双渲染后端、可选模块和平台限制 → 收尾。",
     "CMake · SDK · Doxygen · modules · CI", 0xf126}
}};

struct Presenter {
    int chapter = 0;
    int reset = 0;
    bool notes = false;
    bool recording = false;
    bool light = false;
    bool transparentCanvas = false;
    float screenWidth = 1600;
    float screenHeight = 1000;
    std::size_t semanticCount = 0;
    std::string focusedName = "尚未聚焦";
    float entrance = 1;
    std::string notice;

    void go(int index) {
        chapter = std::clamp(index, 0, static_cast<int>(chapters.size()) - 1);
        entrance = 0;
        notice.clear();
        app::requestUpdate();
    }
};

inline Presenter& presenter() {
    static Presenter value;
    return value;
}

inline int environmentNumber(const char* name, int fallback = 0) {
#if defined(_WIN32)
    char* value = nullptr;
    std::size_t length = 0;
    _dupenv_s(&value, &length, name);
#else
    const char* value = std::getenv(name);
#endif
    const int result = value ? std::atoi(value) : fallback;
#if defined(_WIN32)
    std::free(value);
#endif
    return result;
}

inline bool transparentRequested() {
    static const bool requested = environmentNumber("EUI_EVOLUTION_TRANSPARENT") != 0;
    return requested;
}

inline components::theme::ThemeColorTokens theme() {
    return presenter().light ? components::theme::light() : components::theme::dark();
}

inline eui::Color muted() {
    return presenter().light ? eui::Color("#63718B") : eui::Color("#93A4C0");
}

inline eui::Color cyan() {
    return presenter().light ? eui::Color("#007E99") : eui::Color("#67E8F9");
}

inline eui::Transition motion() {
    return eui::Transition::make(0.22f, eui::Ease::OutCubic);
}

inline std::string number(double value, int digits = 1) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.*f", digits, value);
    return buffer;
}

inline std::string resource(const std::string& path) {
    const auto resolved = eui::platform::resolveResourcePath(path);
    return resolved.empty() ? path : resolved;
}

} // namespace evolution
