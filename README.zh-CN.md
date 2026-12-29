# cyfney-cpp-arduino

[English](README.md)

面向 Arduino 的仅头文件 C++ 工具库。在 Arduino IDE 库管理器中搜索 **`cyfney-cpp`** 即可安装。

## 概览

`cyfney-cpp` 提供一组小而可组合的嵌入式 C++ 基础组件：

- **无需改动构建配置**：每个模块都是 `src/cyf/` 下的单个头文件，无外部依赖。
- **资源占用可预期**：默认使用固定容量容器与栈上缓冲区；除明确标注的 `ByteBuffer` 外不做隐式动态分配。
- **跨平台**：同一套接口可直接用于 AVR（如 Uno、Mega）与 ESP32 系列开发板。
- **适配 Arduino**：每个 sketch 包含 `"cyf.h"`，以便 IDE 的库发现机制定位本库。

## 安装

1. 打开 **Arduino IDE** → **工具** → **管理库...**
2. 搜索 `cyfney-cpp`，点击 **安装**。
3. 打开 **文件** → **示例** → **cyfney-cpp**，即可运行随库提供的示例。

也可使用 Arduino CLI：

```bash
arduino-cli lib install "cyfney-cpp"
```

## 快速上手

下面直接给出完整示例 [`examples/log/log_basic/log_basic.ino`](examples/log/log_basic/log_basic.ino)。选择 **Arduino UNO**，上传后打开串口监视器，波特率设为 **115200**：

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

日志行格式为 `HH.MM.SS.mmm <级别> <文件>:<行号> <函数名>] <消息>`，级别取 `V`、`D`、`I`、`W`、`E` 之一。

## 模块总览

| 模块 | 头文件 | 用途 | 文档 |
| ---- | ------ | ---- | ---- |
| 版本 | `cyf.h` | 库版本常量 | [cyf](docs/cyf/cyf.zh-CN.md) |
| Array | `cyf/array.h` | 元素内嵌的固定长度数组 | [array](docs/cyf/array/array.zh-CN.md) |
| BufferView | `cyf/buffer_view.h` | 非拥有的只读字节视图 | [buffer_view](docs/cyf/buffer_view/buffer_view.zh-CN.md) |
| ByteBuffer | `cyf/byte_buffer.h` | 堆分配字节缓冲区，支持转移语义 | [byte_buffer](docs/cyf/byte_buffer/byte_buffer.zh-CN.md) |
| FixedBuffer | `cyf/fixed_buffer.h` | 容量固定、长度运行期可变的缓冲区 | [fixed_buffer](docs/cyf/fixed_buffer/fixed_buffer.zh-CN.md) |
| CRC8 | `cyf/crc8.h` | 查表法 CRC8 校验 | [crc8](docs/cyf/crc8/crc8.zh-CN.md) |
| COBS | `cyf/cobs.h` | COBS 编码与 `0x00` 分帧 | [cobs](docs/cyf/cobs/cobs.zh-CN.md) |
| RobustFrame | `cyf/robust_frame.h` | 头尾定界、转义与 CRC8 校验的帧编解码 | [robust_frame](docs/cyf/robust_frame/robust_frame.zh-CN.md) |
| Fifo | `cyf/fifo.h` | 单线程环形缓冲区，支持覆盖写 | [fifo](docs/cyf/fifo/fifo.zh-CN.md) |
| SPSC Fifo | `cyf/lockfree/spsc/fifo.h` | 无锁单生产者/单消费者环形缓冲区 | [fifo](docs/cyf/lockfree/spsc/fifo/fifo.zh-CN.md) |
| HysteresisQuantizer | `cyf/hysteresis_quantizer.h` | 带回差的量化器 | [hysteresis_quantizer](docs/cyf/hysteresis_quantizer/hysteresis_quantizer.zh-CN.md) |
| TimedMajorityFilter | `cyf/timed_majority_filter.h` | 时间窗口内的噪声帧多数表决 | [timed_majority_filter](docs/cyf/timed_majority_filter/timed_majority_filter.zh-CN.md) |
| I2C | `cyf/i2c.h` | 8 位寄存器地址的类型化 I2C 读写 | [i2c](docs/cyf/i2c/i2c.zh-CN.md) |
| I2C Wide | `cyf/i2c_wide.h` | 16 位寄存器地址的类型化 I2C 读写 | [i2c_wide](docs/cyf/i2c_wide/i2c_wide.zh-CN.md) |
| Log | `cyf/log.h` | 带时间戳、`printf` 风格与编译期级别的日志 | [log](docs/cyf/log/log.zh-CN.md) |

## 示例索引

| Sketch | 模块 | 适用板 | 说明 |
| ------ | ---- | ------ | ---- |
| [`array/array`](examples/array/array/array.ino) | `cyf/array.h` | 全部 | 聚合初始化、`Fill`、迭代 |
| [`cobs/cobs`](examples/cobs/cobs/cobs.ino) | `cyf/cobs.h` | 全部 | 自测程序，每 2 秒打印 `PASS` |
| [`fifo/fifo`](examples/fifo/fifo/fifo.ino) | `cyf/fifo.h` | 全部 | 单线程 FIFO 接口演示 |
| [`hysteresis_quantizer`](examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino) | `cyf/hysteresis_quantizer.h` | 全部 | 随机输入量化 |
| [`i2c/i2c`](examples/i2c/i2c/i2c.ino) | `cyf/i2c.h` | 全部 | 需要地址 `0x40` 的 I2C 设备 |
| [`i2c/i2c_wide`](examples/i2c/i2c_wide/i2c_wide.ino) | `cyf/i2c_wide.h` | 全部 | 需要地址 `0x40` 的 I2C 设备 |
| [`lockfree/spsc/fifo/fifo`](examples/lockfree/spsc/fifo/fifo/fifo.ino) | `cyf/lockfree/spsc/fifo.h` | 全部 | 单任务接口演示 |
| [`lockfree/spsc/fifo/fifo_sync`](examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino) | `cyf/lockfree/spsc/fifo.h` | ESP32 / ESP32-S3 | 双核生产者/消费者压力测试 |
| [`log/log_basic`](examples/log/log_basic/log_basic.ino) | `cyf/log.h` | 全部 | 日志级别与输出格式 |
| [`log/log_level`](examples/log/log_level/log_level.ino) | `cyf/log.h` | 全部 | 编译期 `CYF_LOG_LEVEL` 控制 |
| [`robust_frame`](examples/robust_frame/robust_frame/robust_frame.ino) | `cyf/robust_frame.h` | 全部 | 转义与 CRC8 往返校验 |
| [`timed_majority_filter`](examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino) | `cyf/timed_majority_filter.h` | 全部 | 传感器噪声状态去抖 |
