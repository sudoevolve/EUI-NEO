#pragma once

#include "core/platform/async.h"

namespace app::async {

/** @copydoc core::async::CancelToken */
using core::async::CancelToken;
/** @copydoc core::async::Result */
using core::async::Result;
/** @brief 按稳定 key 保存的异步任务阶段。 */
using core::async::Status;
/** @brief 发出协作取消请求；任务通过 CancelToken 检查后自行结束。 */
using core::async::cancel;
/** @brief 构造失败的异步结果并保存错误说明。 */
using core::async::failure;
/** @brief 取消同键旧代任务并启动新代；旧结果不会覆盖新请求。 */
using core::async::restart;
/** @brief 按稳定 key 启动一次后台工作；已启动的同键任务不会重复运行。 */
using core::async::runOnce;
/** @brief 查询指定 key 的任务是否仍在运行。 */
using core::async::running;
/** @brief 读取指定 key 的异步状态；未注册时为 Idle。 */
using core::async::status;
/** @brief 构造成功的异步结果；有值重载保存转发后的值。 */
using core::async::success;

} // namespace app::async
