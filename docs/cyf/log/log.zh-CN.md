# 日志（`cyf/log.h`）

面向 Arduino 的轻量级、仅头文件日志组件。每条日志自带 `HH.MM.SS.mmm` 时间戳和 `文件:行号 函数名]` 前缀，输出经由可替换的 sink（默认：AVR 上为 `Serial`，ESP32 上为 `write(fileno(stdout))`）。

## 目录

- [快速上手](#快速上手)
- [日志宏](#日志宏)
- [日志级别过滤](#日志级别过滤)
- [时间戳](#时间戳)
- [配置函数](#配置函数)
- [底层 API](#底层-api)
- [平台说明](#平台说明)
- [示例](#示例)

## 快速上手

编译并烧录完整示例 [`examples/log/log_basic/log_basic.ino`](../../../examples/log/log_basic/log_basic.ino) 到 Arduino UNO，打开串口监视器，波特率设为 **115200**：

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/log.h"

void setup() {
  Serial.begin(115200);

// CLOGx macros use printf-style format strings
// On AVR, %f is not supported by default — use integer scaling instead
#if defined(ARDUINO_ARCH_AVR)
  int temp = 314;  // represents 3.14
  CLOGI("Hello %s! count=%d, hex=0x%X, float=%d.%02d", "world", 42, 0xAB, temp / 100, temp % 100);
  // -> Hello world! count=42, hex=0xAB, float=3.14
#else
  CLOGI("Hello %s! count=%d, hex=0x%08X, float=%.2f", "world", 42, 0xAB, 3.14f);
  // -> Hello world! count=42, hex=0x000000AB, float=3.14
#endif

  // Default severity is INFO — CLOGV and CLOGD are compiled out (zero overhead)
  CLOGV("Verbose: compiled out");
  CLOGD("Debug: compiled out");
  CLOGI("Info: visible");     // ← enabled
  CLOGW("Warning: visible");  // ← enabled
  CLOGE("Error: visible");    // ← enabled
}

void loop() {
  static int s_count = 0;
  CLOGI("tick: %d", s_count++);
  delay(1000);
}
```

Arduino UNO 上的实测输出（时间戳随运行时间变化）：

```text
00.00.00.000 I log_basic.ino:11 setup] Hello world! count=42, hex=0xAB, float=3.14
00.00.00.002 I log_basic.ino:21 setup] Info: visible
00.00.00.006 W log_basic.ino:22 setup] Warning: visible
00.00.00.011 E log_basic.ino:23 setup] Error: visible
00.00.00.015 I log_basic.ino:28 loop] tick: 0
00.00.01.019 I log_basic.ino:28 loop] tick: 1
```

其他级别（`CLOGV`、`CLOGD`、`CLOGW`、`CLOGE`）用法相同——如何启用与关闭见[日志级别过滤](#日志级别过滤)。

## 日志宏

| 宏 | 级别前缀 | 典型用途 |
| -- | ------------ | -------- |
| `CLOGV(fmt, ...)` | `V` | 详细追踪 |
| `CLOGD(fmt, ...)` | `D` | 调试信息 |
| `CLOGI(fmt, ...)` | `I` | 一般信息 |
| `CLOGW(fmt, ...)` | `W` | 警告 |
| `CLOGE(fmt, ...)` | `E` | 错误 |

所有宏均为 `printf` 风格：第一个参数是格式化字符串，可选的附加参数经 `vsnprintf`（AVR 上为 `vsnprintf_P`）格式化，末尾自动追加换行符。

```cpp
CLOGI("count=%u ch=%c str=%s", count, ch, str);
```

日志行格式：

```text
<HH.MM.SS.mmm> <前缀> <文件>:<行号> <函数名>] <消息>\n
```

文件名在编译期被裁剪为去掉目录的基本名（最后一个 `/` 或 `\` 之后的部分）。

## 日志级别过滤

编译期过滤。只有详细度 **不高于** `CYF_LOG_LEVEL` 的宏才展开为代码，更详细的宏展开为空（`void(0)`），不占用任何二进制空间。

日志级别（数字越大越详细，0 表示全部关闭）：

| 级别 | 宏 | 说明 |
| ---- | -- | ---- |
| 0 | `CYF_LOG_LEVEL_NONE` | 关闭全部日志 |
| 1 | `CYF_LOG_LEVEL_ERROR` | |
| 2 | `CYF_LOG_LEVEL_WARN` | |
| 3 | `CYF_LOG_LEVEL_INFO` | **默认值** |
| 4 | `CYF_LOG_LEVEL_DEBUG` | |
| 5 | `CYF_LOG_LEVEL_VERBOSE` | |

在包含头文件之前设置级别（编译选项或宏定义）：

```cpp
#define CYF_LOG_LEVEL (CYF_LOG_LEVEL_DEBUG)
#include "cyf/log.h"
```

或在编译器命令行上：

```text
-DCYF_LOG_LEVEL=CYF_LOG_LEVEL_ERROR
```

默认 `INFO` 级别下：

```cpp
CLOGV("verbose");  // 编译期移除
CLOGD("debug");    // 编译期移除
CLOGI("info");     // 可见
CLOGW("warn");     // 可见
CLOGE("error");    // 可见
```

包含全部级别的可运行示例见 `examples/log/log_level/`。

## 时间戳

时间戳由毫秒计数器渲染为 `HH.MM.SS.mmm`（12 个字符，前导零补齐）。仅使用计数器的低 28 位（约 3 天回绕一次），不含"天"字段。

毫秒来源按优先级依次为：

1. 通过 `set_millis_source()` 注册的用户回调
2. ESP32：`pdTICKS_TO_MS(xTaskGetTickCount())`
3. 其他 Arduino 核心：`millis()`

## 配置函数

以下函数均位于命名空间 `cyf::log`，为 `noexcept` 的 inline 函数。重复调用会覆盖上一次设置的值，因此可在运行期变更；但内部没有同步机制，建议在初始化阶段完成配置。

### `set_millis_source(MillisSource source)`

```cpp
using MillisSource = uint32_t (*)();
void set_millis_source(MillisSource source);
```

覆盖默认的时间戳来源，须传入一个返回已流逝毫秒数（`uint32_t`）的函数。适用于 `millis()` 不可用的平台或测试场景。

### `set_log_sink(LogSink sink)`

```cpp
using LogSink = void (*)(const char* message, size_t length);
void set_log_sink(LogSink sink);
```

将每条格式化后的日志路由到自定义函数。`message` 指向内部格式化缓冲区（仅在本次调用期间有效，需要保留请自行拷贝）；`length` 为需写入的字节数（含末尾换行符）。未设置 sink 时，默认输出为 AVR Arduino 上的 `Serial`，其他平台为 `write(fileno(stdout))`。

```cpp
void MySink(const char* message, size_t length) {
  Serial1.write(message, length);  // 例如从第二个串口输出日志
}

void setup() {
  Serial1.begin(115200);
  cyf::log::set_log_sink(MySink);
}
```

### `set_format_buffer_size(size_t size)`

设置内部格式化缓冲区的大小（字节）。默认值：AVR 上 **256**，其他平台 **512**。调用方须保证 `size > 0`（无运行时检查）。超长消息会被截断：在缓冲区足以容纳 12 字节时间戳加标记时，末尾换行符之前的三个字符会被替换为 `...` 作为截断标记，末尾保留 `\n`。每次 `Log()` 调用都会在栈上分配该缓冲区，请保持其大小明显小于你的栈余量。

## 底层 API

### `cyf::log::Log(const char* fmt, ...)`

所有宏背后的核心格式化函数。先写入时间戳，再用 `vsnprintf`（AVR 上为 `vsnprintf_P`，格式化字符串存于 flash）格式化，最后经 sink 输出。不含级别前缀和 `文件:行号` 装饰——这些由宏补充。

### `cyf::log::ExtractFileNameOffset(path)`

`constexpr` 模板，返回字符串字面量中最后一个路径分隔符之后首个字符的下标，用于在日志行中只嵌入文件基本名。

## 平台说明

- **AVR（Uno、Mega 等）**：整个格式化字符串（含 `文件:行号` 前缀）通过 `PSTR` 存放于 flash，用 `vsnprintf_P` 读取，可大致减半 RAM 占用。注意 `vsnprintf_P` 只从 flash 读取*格式化字符串本身*：`%s` 参数仍须指向 RAM，因此存于 flash 的文件名以 `%S`（avr-libc 扩展）传入。若在 AVR 上直接调用 `Log()` 并使用 `%s` 参数，对应字符串必须位于 RAM 中。
- **ESP32**：时间戳默认取自 FreeRTOS tick 计数；未设置 sink 时通过 `write(fileno(stdout))` 输出（ESP32-S3 开启硬件 USB CDC 时会同时到达 UART0 与 USB CDC）。
- **要求**：C++11 或更高（由 `static_assert` 保证）。非 AVR 目标使用 `<cstdarg>`/`<cstdint>`/`<cstdio>`；AVR 上使用对应的 C 头文件。

## 示例

- [`examples/log/log_basic/log_basic.ino`](../../../examples/log/log_basic/log_basic.ino) —— 快速上手中的完整示例，演示默认 `INFO` 级别及 AVR 与非 AVR 的格式字符串差异。
- [`examples/log/log_level/log_level.ino`](../../../examples/log/log_level/log_level.ino) —— 在包含头文件前设置 `CYF_LOG_LEVEL`，并演示全部五个 `CLOGx` 宏。
