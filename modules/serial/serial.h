#pragma once

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#endif

#if defined(__linux__) || defined(__APPLE__)
#include <termios.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#endif

#include <string>

namespace core::serial {

// -----------------------------------------------------------------------------
// Data bits configuration
// -----------------------------------------------------------------------------
/** @brief 串口每个数据单元的数据位数；支持程度受平台驱动限制。 */
enum class DataBits {
    Bits5 /**< 5 个数据位。 */,
    Bits6 /**< 6 个数据位。 */,
    Bits7 /**< 7 个数据位。 */,
    Bits8 /**< 8 个数据位。 */,
    Bits16 /**< 16 位请求，受后端支持限制。 */
};

// -----------------------------------------------------------------------------
// Stop bits configuration
// -----------------------------------------------------------------------------
/** @brief 串口停止位数。 */
enum class StopBits {
    One /**< 1 个停止位。 */,
    OneAndHalf /**< 1.5 个停止位，受平台支持限制。 */,
    Two /**< 2 个停止位。 */
};

// -----------------------------------------------------------------------------
// Parity configuration
// -----------------------------------------------------------------------------
/** @brief 串口校验位策略。 */
enum class Parity {
    None /**< 不启用该类型或标志。 */,
    Even /**< 偶校验。 */,
    Odd /**< 奇校验。 */,
    Mark /**< 固定标记校验。 */,
    Space /**< 固定空位校验。 */
};

// -----------------------------------------------------------------------------
// Open error codes
// -----------------------------------------------------------------------------
/** @brief 串口打开及参数配置失败的具体阶段。 */
enum class OpenError {
    None /**< 没有错误。 */,
    DeviceNotFound /**< 找不到指定串口设备。 */,
    OpenFailed /**< 打开设备失败。 */,
    PortParamsFailed /**< 读取或设置串口参数失败。 */,
    SpeedNotRecognized /**< 波特率不受支持。 */,
    WriteParamsFailed /**< 写入串口参数失败。 */,
    TimeoutParamsFailed /**< 设置超时参数失败。 */,
    DatabitsNotRecognized /**< 数据位配置不受支持。 */,
    StopbitsNotRecognized /**< 停止位配置不受支持。 */,
    ParityNotRecognized /**< 校验位配置不受支持。 */
};

// -----------------------------------------------------------------------------
// Open result
// -----------------------------------------------------------------------------
/** @brief 串口打开结果；ok 为真时设备已配置成功。 */
struct OpenResult {
    /** @brief 操作是否成功。 */
    bool ok = false;
    /** @brief 操作失败的具体原因。 */
    OpenError error = OpenError::None;

    /** @brief 取得串口打开是否成功的 ok 标志。 */
    explicit operator bool() const { return ok; }
};

// -----------------------------------------------------------------------------
// SerialPort — cross-platform serial communication
// -----------------------------------------------------------------------------
/** @brief 拥有原生串口句柄的非复制对象；关闭或析构释放设备，移动转移所有权。 */
class SerialPort {
public:
    /** @brief 拥有原生串口句柄的非复制对象；关闭或析构释放设备，移动转移所有权。 */
    SerialPort();
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~SerialPort();
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    SerialPort(const SerialPort&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    SerialPort& operator=(const SerialPort&) = delete;
    /** @brief 转移串口所有权；源对象变为关闭状态。 */
    SerialPort(SerialPort&& other) noexcept;
    /** @brief 替换当前对象的值或转移资源；返回当前对象引用。 */
    SerialPort& operator=(SerialPort&& other) noexcept;

    // Open a serial device
    // Returns OpenResult with ok=true on success, or an error code on failure.
    /**
     * @brief 按模式、波特率和数据格式打开串口；失败返回具体 OpenError。
     * @param device 设备路径，如 COM3 或 /dev/ttyUSB0。
     * @param bauds 期望波特率；后端不支持时以错误码报告。
     * @param databits 数据位配置。
     * @param parity 校验位配置。
     * @param stopbits 停止位配置。
     * @return 成功状态与具体打开错误；不通过异常替代 OpenResult。
     */
    OpenResult open(const char* device, unsigned int bauds,
                    DataBits databits = DataBits::Bits8,
                    Parity parity = Parity::None,
                    StopBits stopbits = StopBits::One);

    // Check if device is open
    /** @brief 查询串口是否已持有有效设备句柄。 */
    bool isOpen();

    // Close the device
    /** @brief 关闭串口并释放设备句柄。 */
    void close();

    // Write a single byte
    // Returns 1 on success, -1 on error.
    /** @brief 同步写一个字节；成功返回 1，错误返回负值。 */
    int writeChar(char byte);

    // Read a single byte (with timeout)
    // Returns 1 on success, 0 on timeout, -1 on error.
    /** @brief 读取一个字节；1 为成功，0 为超时，负值为错误，timeoutMs 使用毫秒。 */
    int readChar(char* byte, unsigned int timeoutMs = 0);

    // Write a null-terminated string
    // Returns true on success, false on error.
    /** @brief 同步写入以 NUL 结尾的字符串，不发送终止符；失败返回 false。 */
    bool writeString(const char* str);

    /**
     * @brief 读取到指定终止字符；成功后追加 NUL，超时或容量耗尽时不保证 NUL 结尾。
     * @param str 输出缓冲区，至少可容纳 maxBytes + 1 字节。
     * @param finalChar 结束读取的字符；该字符保留在输出中。
     * @param maxBytes 最多读取的字节数，不包含额外追加的 NUL。
     * @param timeoutMs 总超时毫秒数；0 表示不设置超时。
     * @return 成功返回读取字节数，包含 finalChar、不包含 NUL；超时返回 0，容量耗尽返回 -3，其他错误返回负值。
     */
    int readString(char* str, char finalChar, unsigned int maxBytes,
                   unsigned int timeoutMs = 0);

    // Write an array of bytes
    // Returns true on success, false on error.
    /** @brief 同步写入 count 字节；调用期间 buffer 必须有效，失败返回 false。 */
    bool writeBytes(const void* buffer, unsigned int count);

    // Read an array of bytes (with timeout)
    // Returns number of bytes read on success, negative on error.
    /** @brief 读取最多 maxBytes 字节，返回实际数量；timeoutMs 为毫秒，轮询休眠为微秒。 */
    int readBytes(void* buffer, unsigned int maxBytes,
                  unsigned int timeoutMs = 0,
                  unsigned int sleepDurationUs = 100);

    // Empty the receive buffer
    /** @brief 丢弃串口接收缓冲中尚未读取的内容。 */
    bool flushReceiver();

    // Return the number of bytes in the receive buffer
    /** @brief 查询串口接收缓冲中可读字节数。 */
    int available();

    // Set or clear DTR (pin 4)
    /** @brief 设置 DTR 输出电平；无参数重载设置为有效。 */
    bool setDtr(bool status);
    /** @brief 设置 DTR 输出电平；无参数重载设置为有效。 */
    bool setDtr();
    /** @brief 清除 DTR 输出电平。 */
    bool clearDtr();

    // Set or clear RTS (pin 7)
    /** @brief 设置 RTS 输出电平；无参数重载设置为有效。 */
    bool setRts(bool status);
    /** @brief 设置 RTS 输出电平；无参数重载设置为有效。 */
    bool setRts();
    /** @brief 清除 RTS 输出电平。 */
    bool clearRts();

    // Get modem line status
    /** @brief 查询 CTS 输入电平。 */
    bool isCts();   // Clear To Send (pin 8)
    /** @brief 查询 DSR 输入电平。 */
    bool isDsr();   // Data Set Ready (pin 6)
    /** @brief 查询载波检测 DCD 电平。 */
    bool isDcd();   // Data Carrier Detect (pin 1)
    /** @brief 查询振铃 RI 电平。 */
    bool isRi();    // Ring Indicator (pin 9)
    /** @brief 查询 DTR 电平。 */
    bool isDtr();   // Data Terminal Ready (pin 4)
    /** @brief 查询 RTS 电平。 */
    bool isRts();   // Request To Send (pin 7)

private:
    // Read a string without timeout
    int readStringNoTimeout(char* str, char finalChar, unsigned int maxBytes);

    // Current DTR and RTS state (can't be read on Windows)
    bool currentStateRts_ = true;
    bool currentStateDtr_ = true;

#if defined(_WIN32) || defined(_WIN64)
    bool setReadTimeout(unsigned int timeoutMs);
    HANDLE handle_ = INVALID_HANDLE_VALUE;
    COMMTIMEOUTS timeouts_{};
#endif
#if defined(__linux__) || defined(__APPLE__)
    int fd_ = -1;
#endif
};

} // namespace core::serial
