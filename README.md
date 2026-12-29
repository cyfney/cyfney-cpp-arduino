# cyfney-cpp-arduino

[中文](README.zh-CN.md)

Header-only C++ utilities for Arduino. Install from the Arduino IDE Library Manager by searching **`cyfney-cpp`**.

## Overview

`cyfney-cpp` provides small, composable building blocks for embedded C++ projects:

- **No build system changes**: every module is a single header under `src/cyf/`, with no external dependencies.
- **Predictable resource use**: fixed-capacity containers and stack buffers by default; no hidden dynamic allocation except where explicitly documented (`ByteBuffer`).
- **Cross-platform**: the same API works directly on AVR boards (such as Uno and Mega) and ESP32-series boards.
- **Arduino-friendly**: include `"cyf.h"` in every sketch so the IDE's library discovery locates this library.

## Installation

1. Open **Arduino IDE** → **Tools** → **Manage Libraries...**
2. Search for `cyfney-cpp` and click **Install**.
3. Open **File** → **Examples** → **cyfney-cpp** to try any bundled sketch.

Alternatively, with Arduino CLI:

```bash
arduino-cli lib install "cyfney-cpp"
```

## Quick Start

The following is the complete sketch [`examples/log/log_basic/log_basic.ino`](examples/log/log_basic/log_basic.ino). Select **Arduino UNO**, upload, and open the Serial Monitor at **115200 baud**:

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

Each line is `HH.MM.SS.mmm <level> <file>:<line> <function>] <message>`. The level is one of `V`, `D`, `I`, `W`, `E`.

## Modules

| Module | Header | Purpose | Docs |
| ------ | ------ | ------- | ---- |
| Version | `cyf.h` | Library version constants | [cyf](docs/cyf/cyf.md) |
| Array | `cyf/array.h` | Fixed-capacity array with inline storage | [array](docs/cyf/array/array.md) |
| BufferView | `cyf/buffer_view.h` | Non-owning read-only byte view | [buffer_view](docs/cyf/buffer_view/buffer_view.md) |
| ByteBuffer | `cyf/byte_buffer.h` | Heap-allocated byte buffer with move semantics | [byte_buffer](docs/cyf/byte_buffer/byte_buffer.md) |
| FixedBuffer | `cyf/fixed_buffer.h` | Fixed-capacity buffer with runtime length | [fixed_buffer](docs/cyf/fixed_buffer/fixed_buffer.md) |
| CRC8 | `cyf/crc8.h` | Table-driven CRC8 checksum | [crc8](docs/cyf/crc8/crc8.md) |
| COBS | `cyf/cobs.h` | Consistent Overhead Byte Stuffing framing | [cobs](docs/cyf/cobs/cobs.md) |
| RobustFrame | `cyf/robust_frame.h` | Header/footer framing with escaping and CRC8 | [robust_frame](docs/cyf/robust_frame/robust_frame.md) |
| Fifo | `cyf/fifo.h` | Single-threaded ring buffer, optional overwrite | [fifo](docs/cyf/fifo/fifo.md) |
| SPSC Fifo | `cyf/lockfree/spsc/fifo.h` | Lock-free single-producer/single-consumer ring buffer | [fifo](docs/cyf/lockfree/spsc/fifo/fifo.md) |
| HysteresisQuantizer | `cyf/hysteresis_quantizer.h` | Quantization with hysteresis | [hysteresis_quantizer](docs/cyf/hysteresis_quantizer/hysteresis_quantizer.md) |
| TimedMajorityFilter | `cyf/timed_majority_filter.h` | Time-windowed majority voting over noisy frames | [timed_majority_filter](docs/cyf/timed_majority_filter/timed_majority_filter.md) |
| I2C | `cyf/i2c.h` | Typed reads/writes at 8-bit I2C register addresses | [i2c](docs/cyf/i2c/i2c.md) |
| I2C Wide | `cyf/i2c_wide.h` | Typed reads/writes at 16-bit I2C register addresses | [i2c_wide](docs/cyf/i2c_wide/i2c_wide.md) |
| Log | `cyf/log.h` | Timestamped `printf`-style logging with compile-time levels | [log](docs/cyf/log/log.md) |

## Examples

| Sketch | Module | Boards | Notes |
| ------ | ------ | ------ | ----- |
| [`array/array`](examples/array/array/array.ino) | `cyf/array.h` | All | Aggregate init, `Fill`, iteration |
| [`cobs/cobs`](examples/cobs/cobs/cobs.ino) | `cyf/cobs.h` | All | Self-test; prints `PASS` every 2 s |
| [`fifo/fifo`](examples/fifo/fifo/fifo.ino) | `cyf/fifo.h` | All | Single-threaded FIFO API walkthrough |
| [`hysteresis_quantizer`](examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino) | `cyf/hysteresis_quantizer.h` | All | Random input quantization |
| [`i2c/i2c`](examples/i2c/i2c/i2c.ino) | `cyf/i2c.h` | All | Requires an I2C device at address `0x40` |
| [`i2c/i2c_wide`](examples/i2c/i2c_wide/i2c_wide.ino) | `cyf/i2c_wide.h` | All | Requires an I2C device at address `0x40` |
| [`lockfree/spsc/fifo/fifo`](examples/lockfree/spsc/fifo/fifo/fifo.ino) | `cyf/lockfree/spsc/fifo.h` | All | Single-task API walkthrough |
| [`lockfree/spsc/fifo/fifo_sync`](examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino) | `cyf/lockfree/spsc/fifo.h` | ESP32 / ESP32-S3 | Dual-core producer/consumer stress test |
| [`log/log_basic`](examples/log/log_basic/log_basic.ino) | `cyf/log.h` | All | Levels and output format |
| [`log/log_level`](examples/log/log_level/log_level.ino) | `cyf/log.h` | All | Compile-time `CYF_LOG_LEVEL` control |
| [`robust_frame`](examples/robust_frame/robust_frame/robust_frame.ino) | `cyf/robust_frame.h` | All | Escaping + CRC8 round-trip |
| [`timed_majority_filter`](examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino) | `cyf/timed_majority_filter.h` | All | Debouncing noisy sensor states |
