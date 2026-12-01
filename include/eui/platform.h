#pragma once

#include "core/platform/platform.h"

namespace eui::platform {

/** @copydoc core::platform::FileDialogOptions */
using core::platform::FileDialogOptions;
/** @copydoc core::platform::FileDialogMode */
using core::platform::FileDialogMode;
/** @copydoc core::platform::saveFileDialog */
using core::platform::saveFileDialog;
/** @copydoc core::platform::selectDirectoryDialog */
using core::platform::selectDirectoryDialog;
/** @brief 选择保存路径；取消或失败返回空串，不执行写入。 */
using core::platform::chooseSaveFile;
/** @brief 选择目录并返回路径；取消或失败返回空串。 */
using core::platform::chooseDirectory;
/** @copydoc core::platform::FileDialogResult */
using core::platform::FileDialogResult;
/** @brief 系统对话框的选中、取消或失败状态。 */
using core::platform::FileDialogStatus;
/** @copydoc core::platform::TrayOptions */
using core::platform::TrayOptions;
/** @brief 显示文件选择并返回首个路径；取消或失败返回空串。 */
using core::platform::chooseFile;
/** @brief 显示多文件选择；取消或失败返回空集合。 */
using core::platform::chooseFiles;
/** @brief 同步显示系统文件对话框，结果区分选中、取消与失败。 */
using core::platform::openFileDialog;
/** @brief 请求系统打开 URL；只报告是否成功提交操作，不等待目标应用结束。 */
using core::platform::openUrl;
/** @brief 把资源路径解析为可访问的本地路径，兼容可执行文件旁的 assets。 */
using core::platform::resolveResourcePath;

} // namespace eui::platform
