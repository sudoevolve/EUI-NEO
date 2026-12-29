#pragma once

#include "eui/dsl.h"
#include "eui/types.h"
#include "eui/window.h"

#include <functional>
#include <string>
#include <vector>

namespace app {

/** @brief 子窗口 UI 组合回调，参数为该窗口 Ui 与当前逻辑尺寸。 */
using DslWindowCompose = std::function<void(eui::Ui&, const eui::Screen&)>;

/** @brief 排队等待窗口入口处理的子窗口请求；包含拥有值语义的配置与组合回调。 */
struct DslWindowRequest {
    /** @brief 标题文本。 */
    std::string title = "Window";
    /** @brief 页面状态作用域 id。 */
    std::string pageId = "window";
    /** @brief 窗口清屏背景色。 */
    eui::Color clearColor = {0.16f, 0.18f, 0.20f, 1.0f};
    /** @brief 区域宽度，单位遵循所属类型。 */
    int width = 640;
    /** @brief 区域高度，单位遵循所属类型。 */
    int height = 420;
    /** @brief 是否阻止父窗口输入。 */
    bool modal = false;
    /** @brief 绑定键盘逻辑键回调；文字与 IME 输入走独立接口。 */
    std::function<void(const eui::KeyEvent&)> onKeyEvent;
    /** @brief 子窗口的 UI 组合回调。 */
    DslWindowCompose compose;
    /** @brief 宽高是否使用 compose 逻辑单位。 */
    bool logicalSize = false;
    /** @brief 未命中控件或无可靠坐标时的窗口级文件拖入回调。 */
    std::function<void(const eui::FileDropEvent&)> onFileDrop;
    /** @brief 是否允许此窗口使用 F12 布局检查器。 */
    bool layoutInspector = false;
};

/** @brief 借用应用窗口标题的 UTF-8 字符串。 */
const char* windowTitle();
/** @brief 查询是否把调试统计附加到窗口标题。 */
bool showDebugStatsInTitle();
/** @brief 取得标题统计的刷新间隔，单位为秒。 */
double debugTitleUpdateInterval();
/** @brief 查询是否启用调试叠层。 */
bool showDebugOverlay();
/** @brief 读取配置的帧率上限，0 表示不限帧。 */
double frameRateLimit();
/** @brief 读取初始客户区宽度。 */
int initialWindowWidth();
/** @brief 读取初始客户区高度。 */
int initialWindowHeight();
/** @brief 读取初始窗口横坐标。 */
int initialWindowX();
/** @brief 读取初始窗口纵坐标。 */
int initialWindowY();
/** @brief 查询是否显式设置了初始窗口位置。 */
bool initialWindowPositionSet();
/** @brief 读取原生窗口单位的最小宽度。 */
int minimumWindowWidth();
/** @brief 读取原生窗口单位的最小高度。 */
int minimumWindowHeight();
/** @brief 读取原生窗口单位的最大宽度。 */
int maximumWindowWidth();
/** @brief 读取原生窗口单位的最大高度。 */
int maximumWindowHeight();
/** @brief 查询配置是否允许调整窗口尺寸。 */
bool windowResizable();
/** @brief 查询高 DPI 请求。 */
bool windowHighDpi();
/** @brief 查询系统窗口装饰请求。 */
bool windowDecorated();
/** @brief 查询透明 framebuffer 请求。 */
bool windowTransparent();
/** @brief 查询窗口置顶请求。 */
bool windowAlwaysOnTop();
/** @brief 查询启动最大化请求。 */
bool windowMaximized();
/** @brief 读取配置的额外 UI 缩放比例，不包含窗口 DPI 缩放。 */
float uiScale();
/** @brief 查询是否请求启用系统托盘。 */
bool trayEnabled();
/** @brief 借用系统托盘的 UTF-8 提示标题。 */
const char* trayTitle();
/** @brief 借用托盘图标资源路径。 */
const char* trayIconPath();
/** @brief 唤醒 UI 循环并请求重新组合与绘制；后台结果需要显示时调用。 */
void requestUpdate();
/** @brief 在当前窗口上下文初始化所需资源；失败返回 false。 */
bool initialize(eui::window::Handle window);
/** @brief 按帧时间和窗口度量更新 Runtime；宽高为 framebuffer 像素，返回界面是否发生变化。 */
bool update(eui::window::Handle window, float deltaSeconds, int windowWidth, int windowHeight, float dpiScale, float pointerScale);
/** @brief 按帧时间和窗口度量更新 Runtime；宽高为 framebuffer 像素，返回界面是否发生变化。 */
bool update(eui::window::Handle window, float deltaSeconds, int windowWidth, int windowHeight, float dpiScale, float pointerScale, bool updateRequested);
/** @brief 按帧时间和窗口度量更新 Runtime；宽高为 framebuffer 像素，返回界面是否发生变化。 */
bool update(eui::window::Handle window, float deltaSeconds, int windowWidth, int windowHeight, float dpiScale, float pointerScale, bool updateRequested, bool inputEnabled);
/** @brief 查询是否仍存在需要后续帧推进的动画或动态内容。 */
bool isAnimating();
/** @brief 在当前窗口渲染上下文绘制；窗口宽高使用 framebuffer 像素。 */
void render(int windowWidth, int windowHeight, float dpiScale);
/** @brief 在窗口 GPU 上下文销毁前释放 Runtime 绘制资源。 */
void releaseGraphicsResources();
/** @brief 停止服务并释放所持资源；应在所属运行环境退出前调用。 */
void shutdown();
/** @brief 取出并清空排队的子窗口请求，由窗口入口执行创建。 */
std::vector<DslWindowRequest> consumeWindowRequests();

namespace detail {
void requestFullPaint();
}

} // namespace app
