# Log (`cyf/log.h`)

A lightweight, header-only logging facility for Arduino. Every log line carries a `HH.MM.SS.mmm` timestamp and a `file:line function]` prefix, then goes through a user-replaceable sink (default: `Serial` on AVR, `write()` to `fileno(stdout)` on ESP32).

## Table of Contents

- [Quick Start](#quick-start)
- [Log Macros](#log-macros)
- [Log Level Filtering](#log-level-filtering)
- [Timestamp](#timestamp)
- [Configuration Functions](#configuration-functions)
- [Low-Level API](#low-level-api)
- [Platform Notes](#platform-notes)
- [Examples](#examples)

## Quick Start

Compile and upload the complete sketch [`examples/log/log_basic/log_basic.ino`](../../../examples/log/log_basic/log_basic.ino) to Arduino UNO, then open the Serial Monitor at **115200 baud**:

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

Output on Arduino UNO (timestamps vary with uptime):

```text
00.00.00.000 I log_basic.ino:11 setup] Hello world! count=42, hex=0xAB, float=3.14
00.00.00.002 I log_basic.ino:21 setup] Info: visible
00.00.00.006 W log_basic.ino:22 setup] Warning: visible
00.00.00.011 E log_basic.ino:23 setup] Error: visible
00.00.00.015 I log_basic.ino:28 loop] tick: 0
00.00.01.019 I log_basic.ino:28 loop] tick: 1
```

Other levels (`CLOGV`, `CLOGD`, `CLOGW`, `CLOGE`) work the same way — see [Log Level Filtering](#log-level-filtering) for how they are enabled and disabled.

## Log Macros

| Macro | Level prefix | Typical use |
| ----- | --------------- | ----------- |
| `CLOGV(fmt, ...)` | `V` | Verbose tracing |
| `CLOGD(fmt, ...)` | `D` | Debug information |
| `CLOGI(fmt, ...)` | `I` | Informational messages |
| `CLOGW(fmt, ...)` | `W` | Warnings |
| `CLOGE(fmt, ...)` | `E` | Errors |

All macros are `printf`-style: the first argument is a format string, optional extra arguments are formatted with `vsnprintf` (AVR: `vsnprintf_P`). A newline is appended automatically.

```cpp
CLOGI("count=%u ch=%c str=%s", count, ch, str);
```

Line format:

```text
<HH.MM.SS.mmm> <prefix> <file>:<line> <function>] <message>\n
```

The file name is stripped down to its base name (everything after the last `/` or `\`) at compile time.

## Log Level Filtering

Compile-time filtering. Only macros **at or below** the configured verbosity `CYF_LOG_LEVEL` expand to code; more verbose macros compile to nothing (`void(0)`), leaving zero cost in the binary.

Log levels (higher number = more verbose, 0 disables everything):

| Level | Macro | Notes |
| ----- | ----- | ----- |
| 0 | `CYF_LOG_LEVEL_NONE` | disables all logging |
| 1 | `CYF_LOG_LEVEL_ERROR` | |
| 2 | `CYF_LOG_LEVEL_WARN` | |
| 3 | `CYF_LOG_LEVEL_INFO` | **default** |
| 4 | `CYF_LOG_LEVEL_DEBUG` | |
| 5 | `CYF_LOG_LEVEL_VERBOSE` | |

Set the level before including the header (build flag or define):

```cpp
#define CYF_LOG_LEVEL (CYF_LOG_LEVEL_DEBUG)
#include "cyf/log.h"
```

Or on the compiler command line:

```text
-DCYF_LOG_LEVEL=CYF_LOG_LEVEL_ERROR
```

At the default `INFO` level:

```cpp
CLOGV("verbose");  // compiled out
CLOGD("debug");    // compiled out
CLOGI("info");     // visible
CLOGW("warn");     // visible
CLOGE("error");    // visible
```

A runnable demo with all levels is in `examples/log/log_level/`.

## Timestamp

The timestamp is rendered as `HH.MM.SS.mmm` (12 characters, zero-padded) from a millisecond counter. Only the low 28 bits of the counter are used (wraps every ~3 days); there is no day field.

The millisecond source, in order of priority:

1. A user callback installed via `set_millis_source()`
2. ESP32: `pdTICKS_TO_MS(xTaskGetTickCount())`
3. Any Arduino core: `millis()`

## Configuration Functions

All functions are in namespace `cyf::log`, `noexcept`, and inline. Each setter overwrites the previous value, so it can be called more than once; configure them during initialization, as concurrent calls are not synchronized.

### `set_millis_source(MillisSource source)`

```cpp
using MillisSource = uint32_t (*)();
void set_millis_source(MillisSource source);
```

Overrides the default timestamp source. Must be a function returning elapsed milliseconds (`uint32_t`). Useful on platforms where `millis()` is unavailable, or for testing.

### `set_log_sink(LogSink sink)`

```cpp
using LogSink = void (*)(const char* message, size_t length);
void set_log_sink(LogSink sink);
```

Routes every formatted log line to a custom function. `message` points to the internal format buffer (valid only during the call — copy if you need to keep it); `length` is the number of bytes to write, including the trailing newline. When no sink is set, the default output is `Serial` on AVR Arduino and `write(fileno(stdout))` elsewhere.

```cpp
void MySink(const char* message, size_t length) {
  Serial1.write(message, length);  // e.g. log over a second UART
}

void setup() {
  Serial1.begin(115200);
  cyf::log::set_log_sink(MySink);
}
```

### `set_format_buffer_size(size_t size)`

Sets the size (bytes) of the internal formatting buffer. Defaults: **256** on AVR, **512** elsewhere. The caller must ensure `size > 0` (no runtime check). Longer messages are truncated: the last three characters before the trailing `\n` are replaced by `...` as a truncation marker (when the buffer has room for the 12-byte timestamp plus the marker), with a trailing `\n`. Each `Log()` call allocates this buffer on the stack, so keep it comfortably below your stack headroom.

## Low-Level API

### `cyf::log::Log(const char* fmt, ...)`

The core formatting function behind the macros. Prepends the timestamp, formats with `vsnprintf` (AVR: `vsnprintf_P`, format string read from flash), then writes through the sink. No level prefix or `file:line` decoration — the macros add those.

### `cyf::log::ExtractFileNameOffset(path)`

`constexpr` template that returns the index of the first character after the last path separator in a string literal. Used to embed only the base file name in log lines.

## Platform Notes

- **AVR (Uno, Mega, ...)**: The entire format string — including the `file:line` prefix — lives in flash via `PSTR` and is read with `vsnprintf_P`, roughly halving RAM usage. Note that `vsnprintf_P` only reads the *format string* from flash: `%s` arguments must still point to RAM, so the flash-resident file name is passed with `%S` (avr-libc extension). If you call `Log()` directly with a `%s` argument on AVR, the string must be in RAM.
- **ESP32**: Timestamps come from the FreeRTOS tick count by default; without a sink, output goes through `write(fileno(stdout))` (on ESP32-S3 with hardware USB CDC this reaches both UART0 and USB CDC).
- **Requirements**: C++11 or later (enforced by `static_assert`). On non-AVR targets, `<cstdarg>`/`<cstdint>`/`<cstdio>` are used; on AVR, the C forms are used.

## Examples

- [`examples/log/log_basic/log_basic.ino`](../../../examples/log/log_basic/log_basic.ino) — complete sketch shown in Quick Start; default `INFO` level, AVR vs. non-AVR format strings.
- [`examples/log/log_level/log_level.ino`](../../../examples/log/log_level/log_level.ino) — sets `CYF_LOG_LEVEL` before including headers and demonstrates all five `CLOGx` macros.
