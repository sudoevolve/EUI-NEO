#pragma once

#include <string>

namespace core::async {
struct CancelToken;
}

namespace core::network {

/** @brief 以键查询的文本请求快照；ready 区分未完成与已完成，ok 表示成功。 */
struct TextResult {
    /** @brief 异步结果是否已经完成。 */
    bool ready = false;
    /** @brief 操作是否成功。 */
    bool ok = false;
    /** @brief 网络响应正文；ready 且 ok 时读取。 */
    std::string body;
};

/** @brief 识别 HTTP 或 HTTPS URL，不执行网络请求。 */
bool isHttpUrl(const std::string& url);
/** @brief 按缓存键、扩展名和 bucket 生成磁盘缓存路径。 */
std::string cacheFilePath(const std::string& key, const std::string& extension, const std::string& bucket);
/** @brief 同步下载到本地文件；调用方可提供协作取消标记，失败返回 false。 */
bool downloadUrlToFile(const std::string& url, const std::string& localPath, const async::CancelToken* cancelToken = nullptr);
/** @brief 同步下载 UTF-8 或字节内容到字符串；失败返回 false。 */
bool downloadUrlToString(const std::string& url, std::string& output, const async::CancelToken* cancelToken = nullptr);

/** @brief 按 key 发起后台文本请求，通过 textResult 查询状态。 */
void requestText(const std::string& key, const std::string& url);
/** @brief 取得按 key 缓存的请求状态与正文快照。 */
TextResult textResult(const std::string& key);
/** @brief 取走已完成的文本请求结果并移除缓存记录，使 key 可重用；未完成或不存在时返回空结果。 */
TextResult consumeTextResult(const std::string& key);
/** @brief 停止服务并释放所持资源；应在所属运行环境退出前调用。 */
void shutdown();

} // namespace core::network
