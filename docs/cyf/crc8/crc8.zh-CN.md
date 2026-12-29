# CRC8 校验（`cyf/crc8.h`）

查表法 8 位 CRC 校验和，供 `robust_frame` 检测分帧载荷的数据损坏。

## 目录

- [快速上手](#快速上手)
- [算法](#算法)
- [API](#api)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/crc8.h"

void setup() {
  Serial.begin(115200);

  const uint8_t data[3] = {0x01, 0x02, 0x03};
  const uint8_t crc = cyf::crc8::Calculate(data, sizeof(data));

  Serial.print("crc=0x");
  Serial.println((unsigned)crc, HEX);
}

void loop() {}
```

输出（串口监视器 115200）：

```text
crc=0xC1
```

## 算法

`Calculate()` 以 `0xFF` 作为内部累加器初值，逐字节经 256 项查表更新，最后返回累加器与 `0xFF` 的异或。空输入（`size == 0`）返回 `0x00`。

该函数是确定性的：相同的字节序列总是得到相同的校验和。它用于检测偶然的数据损坏，不是密码学哈希。

## API

| 函数 | 签名 | 含义 |
| ---- | ---- | ---- |
| `Calculate` | `inline uint8_t Calculate(const uint8_t* data, size_t size) noexcept` | 返回从 `data` 起始的 `size` 个字节的 8 位校验和 |

前置条件：`size > 0` 时 `data` 必须指向 `size` 个可读字节；仅当 `size == 0` 时 `data` 可为 `nullptr`。`cyf::crc8::internal::Lookup()` 属于实现细节，不是公开 API。

## 配置

无宏，也无模板参数；查表为头文件内的 `static constexpr` 数组。

## 平台说明

- **AVR**：256 字节查表通过 `PROGMEM` 存放于 flash，用 `pgm_read_byte` 读取，不占用 SRAM。仅当定义 `__AVR__` 时包含 `<avr/pgmspace.h>`。
- **ESP32 / ESP32-S3**：查表位于 flash/rodata，直接下标访问。
- **无动态分配**：仅头文件，`inline`、`noexcept`，需要 C++11 或更高。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

`crc8` 没有独立 sketch，由 [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) 间接验证：该示例为每帧附加 CRC 并在解码时校验。

## 参见

- [RobustFrame](../robust_frame/robust_frame.zh-CN.md) —— 结合转义与本 CRC8 的分帧方案
- [COBS](../cobs/cobs.zh-CN.md) —— 仅分帧、不校验完整性，可与 CRC8 叠加使用
