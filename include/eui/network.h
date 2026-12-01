#pragma once

#include "core/platform/network.h"

namespace eui::network {

/** @copydoc core::network::TextResult */
using core::network::TextResult;
/** @brief 按缓存键、扩展名和 bucket 生成磁盘缓存路径。 */
using core::network::cacheFilePath;
/** @brief 取走已完成的文本请求结果并移除缓存记录，使 key 可重用；未完成或不存在时返回空结果。 */
using core::network::consumeTextResult;
/** @brief 同步下载到本地文件；调用方可提供协作取消标记，失败返回 false。 */
using core::network::downloadUrlToFile;
/** @brief 同步下载 UTF-8 或字节内容到字符串；失败返回 false。 */
using core::network::downloadUrlToString;
/** @brief 识别 HTTP 或 HTTPS URL，不执行网络请求。 */
using core::network::isHttpUrl;
/** @brief 按 key 发起后台文本请求，通过 textResult 查询状态。 */
using core::network::requestText;
/** @brief 停止服务并释放所持资源；应在所属运行环境退出前调用。 */
using core::network::shutdown;
/** @brief 取得按 key 缓存的请求状态与正文快照。 */
using core::network::textResult;

} // namespace eui::network
