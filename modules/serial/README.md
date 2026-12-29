# Serial Module

Link `eui::module_serial` to use the cross-platform serial port API. Enable `EUI_ENABLE_MODULES` before adding EUI-NEO from source, or use an SDK that exports the serial target.

The UI example is [examples/serial_tool.cpp](examples/serial_tool.cpp).
Enable `EUI_ENABLE_MODULES=ON` and `EUI_BUILD_APPS=ON`, then build target
`serial_tool`. It is a module example rather than an `EUI_BUILD_USER_APPS` target.
The `serial_port` regression test lives in `tests/`, links `eui::module_serial`,
and is registered when `EUI_BUILD_TEST_FIXTURES=ON`.

`SerialPort` 独占系统串口资源，不可复制，可通过 `std::move` 转移所有权。`open()` 在新设备全部配置成功后才替换当前连接；失败时释放本次创建的资源，并保留原有连接（若存在）。移动后的源对象处于关闭状态。

## Usage

Run blocking I/O on a worker thread. Pass a device path such as `COM3` or `/dev/ttyUSB0` and a worker-owned output string. This example sends an AT command and reads one line.

```cpp
#include "modules/serial/serial.h"
#include <string>

int queryDevice(const char* device, std::string& response) {
    response.clear();
    core::serial::SerialPort port;
    if (!port.open(device, 115200)) return -1;
    if (!port.writeString("AT\r\n")) return -1;
    char reply[256];
    const int n = port.readString(reply, '\n', sizeof(reply) - 1, 1000);
    if (n > 0) response.assign(reply, n);
    return n;
}
```

Reserve one extra byte for the trailing NUL. A positive count includes the delimiter. A timeout returns zero. A full buffer without a delimiter returns `-3`. Only use the returned text on success.

## API

The module provides `core::serial::SerialPort` for serial communication over
RS-232 / UART devices. Supports Windows (Win32 API) and Unix (POSIX termios).

### Configuration enums

- `core::serial::DataBits` — Bits5, Bits6, Bits7, Bits8, Bits16
- `core::serial::StopBits` — One, OneAndHalf, Two
- `core::serial::Parity` — None, Even, Odd, Mark, Space

### Open result

`core::serial::OpenResult` with `ok` flag and `OpenError` enum for diagnosing
open failures (DeviceNotFound, OpenFailed, SpeedNotRecognized, etc.).

### Supported baud rates

Windows: 110–256000. Linux: 110–115200 standard, up to 4 Mbit/s conditionally
(depending on kernel support).

### Modem control

DTR, RTS, CTS, DSR, DCD, RI line status query and control.
