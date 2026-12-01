#pragma once

#include <string>
#include <vector>

#include "core/window/window_backend.h"

namespace core::platform {

/** @brief 系统托盘的提示文字与图标资源配置。 */
struct TrayOptions {
    /** @brief 托盘悬停提示文本。 */
    std::string tooltip;
    /** @brief 本地图标资源路径。 */
    std::string iconPath;
};

/** @brief 文件系统对话框模式。 */
enum class FileDialogMode { OpenFile /**< 选择已有文件。 */, SaveFile /**< 选择保存路径，不写入文件。 */, Directory /**< 选择目录。 */ };

/** @brief 文件与目录对话框配置；保存模式只选择路径，不写入文件。 */
struct FileDialogOptions {
    /** @brief 系统对话框提示文本。 */
    std::string prompt;
    /** @brief 允许的文件扩展名集合。 */
    std::vector<std::string> allowedExtensions;
    /** @brief 系统对话框初始目录。 */
    std::string initialDirectory;
    /** @brief 文件类型筛选器显示名称。 */
    std::string filterName;
    /** @brief 是否允许多选文件。 */
    bool allowMultiple = false;
    /** @brief 文件、目录或保存等操作模式。 */
    FileDialogMode mode = FileDialogMode::OpenFile;
    /** @brief 保存模式的默认文件名。 */
    std::string defaultFileName;
    /** @brief 借用的父窗口句柄，不转移所有权。 */
    window::Handle parent = nullptr;
};

/** @brief 系统对话框的选中、取消或失败状态。 */
enum class FileDialogStatus {
    Selected /**< 已选中有效路径。 */,
    Cancelled /**< 用户取消。 */,
    Failed /**< 任务失败。 */
};

/** @brief 文件对话框结果，区分选中、取消与失败，并携带路径和错误信息。 */
struct FileDialogResult {
    /** @brief 操作状态，区分成功、取消与失败。 */
    FileDialogStatus status = FileDialogStatus::Cancelled;
    /** @brief 选中的本地路径集合。 */
    std::vector<std::string> paths;
    /** @brief 操作失败的具体原因。 */
    std::string error;

    /** @brief 查询用户是否确认选中了至少一个路径。 */
    bool selected() const {
        return status == FileDialogStatus::Selected && !paths.empty();
    }
};

/** @brief 尝试修复不可用的进程工作目录，返回是否成功。 */
bool repairCurrentWorkingDirectory();
/** @brief 把资源路径解析为可访问的本地路径，兼容可执行文件旁的 assets。 */
std::string resolveResourcePath(const std::string& path);
/** @brief 请求系统打开 URL；只报告是否成功提交操作，不等待目标应用结束。 */
bool openUrl(const std::string& url);
/**
 * @brief 同步显示系统文件对话框，结果区分选中、取消与失败。
 * @param options 初始目录、筛选、多选与父窗口配置。
 * @return Selected、Cancelled 或 Failed；失败原因保存在 error。
 * @note 这是同步系统对话框调用，不在后台工作线程中驱动应用 UI。
 */
FileDialogResult openFileDialog(const FileDialogOptions& options = {});
/** @brief 保存路径选择；确认后仍由调用方写入文件。 */
FileDialogResult saveFileDialog(const FileDialogOptions& options = {});
/** @brief 选择本地目录。 */
FileDialogResult selectDirectoryDialog(const FileDialogOptions& options = {});
/** @brief 选择保存路径；取消或失败返回空串，不执行写入。 */
std::string chooseSaveFile(const FileDialogOptions& options = {});
/** @brief 选择目录并返回路径；取消或失败返回空串。 */
std::string chooseDirectory(const FileDialogOptions& options = {});
/** @brief 显示文件选择并返回首个路径；取消或失败返回空串。 */
std::string chooseFile(const FileDialogOptions& options = {});
/** @brief 显示多文件选择；取消或失败返回空集合。 */
std::vector<std::string> chooseFiles(const FileDialogOptions& options = {});
/** @brief 创建系统托盘资源，失败或后端不支持返回 false。 */
bool initializeTray(const TrayOptions& options);
/** @brief 查询托盘资源是否已经创建。 */
bool isTrayInitialized();
/** @brief 处理托盘事件；blocking 控制是否允许等待事件。 */
void pollTray(bool blocking = false);
/** @brief 取出并清除托盘请求显示主窗口的标记。 */
bool consumeTrayShowRequested();
/** @brief 取出并清除托盘请求退出应用的标记。 */
bool consumeTrayExitRequested();
/** @brief 销毁系统托盘与菜单资源。 */
void shutdownTray();
/** @brief 提供 IME 候选框的窗口定位矩形，单位遵循窗口输入桥接接口。 */
void setImeCursorRect(window::Handle window, float x, float y, float width, float height);
/** @brief 唤醒窗口循环并标记需要绘制。 */
void requestFrame();
/** @brief 请求下一次 UI 重新组合，并唤醒窗口循环。 */
void requestUiUpdate();
/** @brief 取出并清除 UI 更新请求。 */
bool consumeUiUpdate();
/** @brief 取出并清除绘制请求。 */
bool consumeFrameRequest();

} // namespace core::platform
