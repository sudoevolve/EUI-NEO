#pragma once

#include "eui/app.h"
#include "eui/async.h"

#include <cmath>
#include <functional>
#include <string>
#include <utility>

namespace app {

/** @brief 应用启动配置；由 dslAppConfig 返回稳定引用，窗口入口读取配置并驱动 UI 生命周期。 */
struct DslAppConfig {
    /** @brief 窗口标题文本。 */
    std::string titleValue = "App";
    /** @brief 页面状态作用域 id。 */
    std::string pageIdValue = "app";
    /** @brief 平台应用标识。 */
    std::string appIdValue;
    /** @brief 窗口每帧清屏背景色。 */
    eui::Color clearColorValue = {0.16f, 0.18f, 0.20f, 1.0f};
    /** @brief 初始客户区宽度；单位由 logicalWindowSizeValue 决定。 */
    int windowWidthValue = 800;
    /** @brief 初始客户区高度；单位由 logicalWindowSizeValue 决定。 */
    int windowHeightValue = 600;
    /** @brief 原生窗口坐标系横坐标。 */
    int windowXValue = 0;
    /** @brief 原生窗口坐标系纵坐标。 */
    int windowYValue = 0;
    /** @brief 是否显式指定初始窗口位置。 */
    bool windowPositionSetValue = false;
    /** @brief 最小原生窗口宽度，0 不限制。 */
    int minWindowWidthValue = 0;
    /** @brief 最小原生窗口高度，0 不限制。 */
    int minWindowHeightValue = 0;
    /** @brief 最大原生窗口宽度，0 不限制。 */
    int maxWindowWidthValue = 0;
    /** @brief 最大原生窗口高度，0 不限制。 */
    int maxWindowHeightValue = 0;
    /** @brief 是否允许用户调整窗口尺寸。 */
    bool resizableValue = true;
    /** @brief 是否请求高 DPI framebuffer。 */
    bool highDpiValue = true;
    /** @brief 是否请求系统窗口装饰。 */
    bool decoratedValue = true;
    /** @brief 是否请求 alpha framebuffer。 */
    bool transparentValue = false;
    /** @brief 是否请求窗口置顶。 */
    bool alwaysOnTopValue = false;
    /** @brief 是否请求最大化启动。 */
    bool maximizedValue = false;
    /** @brief 额外 UI 缩放比例，不包含 DPI 缩放。 */
    float uiScaleValue = 1.0f;
#if defined(EUI_DEBUG_BUILD)
    /** @brief 是否把调试统计附加到窗口标题；调试构建默认启用。 */
    bool showDebugStatsInTitleValue = true;
    /** @brief 是否显示调试叠层；调试构建默认启用。 */
    bool showDebugOverlayValue = true;
#else
    /** @brief 是否把调试统计附加到窗口标题。 */
    bool showDebugStatsInTitleValue = false;
    /** @brief 是否显示调试叠层。 */
    bool showDebugOverlayValue = false;
#endif
    /** @brief 标题统计刷新间隔，单位为秒。 */
    double debugTitleIntervalValue = 1.0;
    /** @brief 可选调试叠层组合函数。 */
    std::function<void(eui::Ui&, const eui::Screen&)> debugOverlayCompose;
    /** @brief 主动限帧的每秒帧数上限；0 表示不限帧。 */
    double fpsValue = 90.0;
    /** @brief 窗口图标资源路径。 */
    std::string iconPathValue = "assets/icon.png";
    /** @brief 启动时默认文本字体文件。 */
    std::string textFontFileValue;
    /** @brief 启动时默认图标字体文件。 */
    std::string iconFontFileValue;
    /** @brief 是否请求启用系统托盘。 */
    bool trayEnabledValue = false;
    /** @brief 系统托盘提示标题。 */
    std::string trayTitleValue;
    /** @brief 系统托盘图标资源路径。 */
    std::string trayIconPathValue;
    /** @brief 未被焦点节点消费的逻辑键回调。 */
    std::function<void(const eui::KeyEvent&)> keyEventHandler;
    /** @brief 窗口和 Runtime 初始化后的启动回调。 */
    std::function<void()> startHandler;
    /** @brief 可选的原生窗口深色模式提供函数，在 UI 线程更新时读取。 */
    std::function<bool()> windowDarkModeHandler;
    /** @brief 设备销毁前的 UI 线程退出回调。 */
    std::function<void()> shutdownHandler;
    /** @brief 初始客户区是否使用逻辑单位。 */
    bool logicalWindowSizeValue = false;
    /** @brief 未命中控件或无可靠坐标时的窗口级文件拖入回调。 */
    std::function<void(const eui::FileDropEvent&)> fileDropHandler;
    /** @brief 允许主窗口使用 F12 布局检查器，所有构建默认关闭。 */
    bool layoutInspectorValue = false;

    /** @brief 设置窗口或组件标题文本。 */
    DslAppConfig& title(std::string value) { titleValue = std::move(value); return *this; }
    /** @brief 指定页面状态作用域；同一页面应保持稳定。 */
    DslAppConfig& pageId(std::string value) { pageIdValue = std::move(value); return *this; }
    /** @brief 指定应用标识，用于持久状态或平台应用识别。 */
    DslAppConfig& appId(std::string value) { appIdValue = std::move(value); return *this; }
    /** @brief 设置窗口每帧清屏背景色。 */
    DslAppConfig& clearColor(const eui::Color& value) { clearColorValue = value; return *this; }
    /** @brief 设置背景颜色。 */
    DslAppConfig& background(const eui::Color& value) { return clearColor(value); }
    /** @brief 原生窗口单位的客户区尺寸；逻辑布局尺寸请使用 logicalWindowSize。 */
    DslAppConfig& windowSize(int width, int height) {
        logicalWindowSizeValue = false;
        windowWidthValue = width;
        windowHeightValue = height;
        return *this;
    }
    /** @brief 初始客户区使用与 compose 相同的逻辑单位，自动计入当前 DPI 和 uiScale。 */
    DslAppConfig& logicalWindowSize(int width, int height) {
        windowSize(width, height); logicalWindowSizeValue = true; return *this;
    }
    /** @brief 设置初始客户区宽度，保留当前原生或逻辑尺寸模式。 */
    DslAppConfig& windowWidth(int value) { windowWidthValue = value; return *this; }
    /** @brief 设置初始客户区高度，保留当前原生或逻辑尺寸模式。 */
    DslAppConfig& windowHeight(int value) { windowHeightValue = value; return *this; }
    /** @brief 指定初始窗口位置，使用平台原生窗口坐标。 */
    DslAppConfig& windowPosition(int x, int y) {
        windowXValue = x;
        windowYValue = y;
        windowPositionSetValue = true;
        return *this;
    }
    /** @brief 不固定初始坐标，让入口使用居中策略。 */
    DslAppConfig& centerWindow() {
        windowPositionSetValue = false;
        return *this;
    }
    /** @brief 设置原生窗口单位的最小客户区尺寸；0 不限制对应方向。 */
    DslAppConfig& minWindowSize(int width, int height) {
        minWindowWidthValue = width;
        minWindowHeightValue = height;
        return *this;
    }
    /** @brief 设置原生窗口单位的最大客户区尺寸；0 不限制对应方向。 */
    DslAppConfig& maxWindowSize(int width, int height) {
        maxWindowWidthValue = width;
        maxWindowHeightValue = height;
        return *this;
    }
    /** @brief 控制是否允许调整尺寸。 */
    DslAppConfig& resizable(bool value = true) { resizableValue = value; return *this; }
    /** @brief 请求高 DPI 窗口；布局仍使用逻辑单位。 */
    DslAppConfig& highDpi(bool value = true) { highDpiValue = value; return *this; }
    /** @brief 控制是否请求系统窗口装饰。 */
    DslAppConfig& decorated(bool value = true) { decoratedValue = value; return *this; }
    /** @brief 动态指定原生窗口深色模式；未设置时保留平台默认装饰。 */
    DslAppConfig& windowDarkMode(std::function<bool()> callback) {
        windowDarkModeHandler = std::move(callback);
        return *this;
    }
    /** @brief 请求带 alpha 的 framebuffer（自绘圆角窗口）。平台不支持时 framebufferTransparent 返回 false。 */
    DslAppConfig& transparent(bool value = true) { transparentValue = value; return *this; }
    /** @brief 控制是否请求窗口置顶。 */
    DslAppConfig& alwaysOnTop(bool value = true) { alwaysOnTopValue = value; return *this; }
    /** @brief 控制启动时是否请求最大化。 */
    DslAppConfig& maximized(bool value = true) { maximizedValue = value; return *this; }
    /** @brief 设置额外 UI 缩放；非有限或非正值回退为 1。 */
    DslAppConfig& uiScale(float value) {
        uiScaleValue = std::isfinite(value) && value > 0.0f ? value : 1.0f;
        return *this;
    }
    /** @brief 控制是否把调试统计附加到窗口标题。 */
    DslAppConfig& showDebugStatsInTitle(bool value = true) {
        showDebugStatsInTitleValue = value;
        return *this;
    }
    /** @brief 设置标题统计刷新间隔，单位为秒；非法值回退为 1 秒。 */
    DslAppConfig& debugTitleInterval(double value) {
        debugTitleIntervalValue = std::isfinite(value) && value > 0.0 ? value : 1.0;
        return *this;
    }
    /** @brief 控制是否显示调试叠层。 */
    DslAppConfig& showDebugOverlay(bool value = true) {
        showDebugOverlayValue = value;
        return *this;
    }
    /** @brief 显式启用或关闭布局检查器，独立于调试叠层。 */
    DslAppConfig& layoutInspector(bool value) { layoutInspectorValue = value; return *this; }
    /** @brief 提供自定义调试叠层组合函数，在窗口 UI 更新阶段执行。 */
    DslAppConfig& onDebugOverlay(std::function<void(eui::Ui&, const eui::Screen&)> callback) {
        debugOverlayCompose = std::move(callback);
        return *this;
    }
    /** @brief 设置帧率上限；0 不施加主动限帧，不代表禁用按需更新。 */
    DslAppConfig& fps(double value) { fpsValue = value; return *this; }
    /** @brief 设置窗口图标资源路径。 */
    DslAppConfig& iconPath(std::string value) { iconPathValue = std::move(value); return *this; }
    /** @brief 设置默认文本字体文件。 */
    DslAppConfig& textFont(std::string value) { textFontFileValue = std::move(value); return *this; }
    /** @brief 设置默认图标字体文件；codepoint 需与所选字体一致。 */
    DslAppConfig& iconFont(std::string value) { iconFontFileValue = std::move(value); return *this; }
    /** @brief 同时指定默认文本与图标字体文件。 */
    DslAppConfig& fonts(std::string textFont, std::string iconFont = {}) {
        textFontFileValue = std::move(textFont);
        iconFontFileValue = std::move(iconFont);
        return *this;
    }
    /** @brief 控制是否启用系统托盘；平台和构建必须提供托盘后端。 */
    DslAppConfig& tray(bool value = true) {
        trayEnabledValue = value;
        return *this;
    }
    /** @brief 设置系统托盘提示标题。 */
    DslAppConfig& trayTitle(std::string value) {
        trayTitleValue = std::move(value);
        return *this;
    }
    /** @brief 设置系统托盘图标路径。 */
    DslAppConfig& trayIcon(std::string value) {
        trayIconPathValue = std::move(value);
        return *this;
    }
    /** @brief 绑定键盘逻辑键回调；文字与 IME 输入走独立接口。 */
    DslAppConfig& onKeyEvent(std::function<void(const eui::KeyEvent&)> handler) {
        keyEventHandler = std::move(handler);
        return *this;
    }
    /** @brief 绑定窗口级拖入回调；使用坐标前先检查 event.hasPosition。 */
    DslAppConfig& onFileDrop(std::function<void(const eui::FileDropEvent&)> handler) {
        fileDropHandler = std::move(handler);
        return *this;
    }
    /** @brief 主窗口和 Runtime 初始化后、首次 compose 前，在 UI/渲染线程调用一次。 */
    DslAppConfig& onStart(std::function<void()> handler) {
        startHandler = std::move(handler);
        return *this;
    }
    /** @brief UI/渲染线程退出回调，在主窗口 GPU 设备销毁前释放应用资源引用。 */
    DslAppConfig& onShutdown(std::function<void()> handler) {
        shutdownHandler = std::move(handler);
        return *this;
    }
};

/** @brief DSL 子窗口配置；通过 openWindow 提交，不直接创建原生窗口。 */
struct DslWindowConfig {
    /** @brief 窗口标题文本。 */
    std::string titleValue = "Window";
    /** @brief 页面状态作用域 id。 */
    std::string pageIdValue = "window";
    /** @brief 窗口每帧清屏背景色。 */
    eui::Color clearColorValue = {0.16f, 0.18f, 0.20f, 1.0f};
    /** @brief 初始客户区宽度；单位由 logicalWindowSizeValue 决定。 */
    int windowWidthValue = 640;
    /** @brief 初始客户区高度；单位由 logicalWindowSizeValue 决定。 */
    int windowHeightValue = 420;
    /** @brief 是否阻止父窗口输入。 */
    bool modalValue = false;
    /** @brief 未被焦点节点消费的逻辑键回调。 */
    std::function<void(const eui::KeyEvent&)> keyEventHandler;
    /** @brief 初始客户区是否使用逻辑单位。 */
    bool logicalWindowSizeValue = false;
    /** @brief 未命中控件或无可靠坐标时的窗口级文件拖入回调。 */
    std::function<void(const eui::FileDropEvent&)> fileDropHandler;
    /** @brief 子窗口的 F12 布局检查器默认关闭，不继承主窗口设置。 */
    bool layoutInspectorValue = false;

    /** @brief 设置窗口或组件标题文本。 */
    DslWindowConfig& title(std::string value) { titleValue = std::move(value); return *this; }
    /** @brief 指定页面状态作用域；同一页面应保持稳定。 */
    DslWindowConfig& pageId(std::string value) { pageIdValue = std::move(value); return *this; }
    /** @brief 设置窗口每帧清屏背景色。 */
    DslWindowConfig& clearColor(const eui::Color& value) { clearColorValue = value; return *this; }
    /** @brief 设置背景颜色。 */
    DslWindowConfig& background(const eui::Color& value) { return clearColor(value); }
    /** @brief 指定初始客户区原生窗口单位宽高，并切换到原生尺寸模式。 */
    DslWindowConfig& windowSize(int width, int height) {
        logicalWindowSizeValue = false;
        windowWidthValue = width;
        windowHeightValue = height;
        return *this;
    }
    /** @brief 初始客户区使用 compose 逻辑单位；继承主应用的 uiScale。 */
    DslWindowConfig& logicalWindowSize(int width, int height) {
        windowSize(width, height); logicalWindowSizeValue = true; return *this;
    }
    /** @brief 设置初始客户区宽度，保留当前原生或逻辑尺寸模式。 */
    DslWindowConfig& windowWidth(int value) { windowWidthValue = value; return *this; }
    /** @brief 设置初始客户区高度，保留当前原生或逻辑尺寸模式。 */
    DslWindowConfig& windowHeight(int value) { windowHeightValue = value; return *this; }
    /** @brief 指定子窗口是否阻止父窗口输入。 */
    DslWindowConfig& modal(bool value = true) { modalValue = value; return *this; }
    /** @brief 显式启用或关闭此子窗口的布局检查器。 */
    DslWindowConfig& layoutInspector(bool value) { layoutInspectorValue = value; return *this; }
    /** @brief 绑定键盘逻辑键回调；文字与 IME 输入走独立接口。 */
    DslWindowConfig& onKeyEvent(std::function<void(const eui::KeyEvent&)> handler) {
        keyEventHandler = std::move(handler);
        return *this;
    }
    /** @brief 绑定窗口级拖入回调；使用坐标前先检查 event.hasPosition。 */
    DslWindowConfig& onFileDrop(std::function<void(const eui::FileDropEvent&)> handler) {
        fileDropHandler = std::move(handler);
        return *this;
    }
};

/** @brief 由应用实现并返回生命周期稳定的启动配置引用。 */
const DslAppConfig& dslAppConfig();
/** @brief 由应用声明本帧界面；screen 为当前可用逻辑尺寸。 */
void compose(eui::Ui& ui, const eui::Screen& screen);

/** @brief 提交子窗口创建请求；composeFn 在子窗口的 UI 更新阶段执行。 */
void openWindow(const DslWindowConfig& config, DslWindowCompose composeFn);
/** @brief 提交子窗口创建请求；composeFn 在子窗口的 UI 更新阶段执行。 */
void openWindow(const char* title, int width, int height, DslWindowCompose composeFn);

} // namespace app
