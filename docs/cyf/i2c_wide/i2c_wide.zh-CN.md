# I2C 宽地址读写（`cyf/i2c_wide.h`）

基于 Arduino `TwoWire` 的类型化与原始字节 I2C 寄存器读写，使用 16 位寄存器/内存地址（先发送高字节）。

## 目录

- [快速上手](#快速上手)
- [寻址与失败行为](#寻址与失败行为)
- [API](#api)
  - [原始字节传输](#原始字节传输)
  - [类型化传输](#类型化传输)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

完整示例 [`examples/i2c/i2c_wide/i2c_wide.ino`](../../../examples/i2c/i2c_wide/i2c_wide.ino) 演示通过 16 位寄存器 `0x1234` 对地址 `0x40` 设备执行全部重载。烧录到 Arduino UNO 前请先连接相应设备：

```cpp
#include <Wire.h>

#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/i2c_wide.h"

void setup() {
  Wire.begin();

  // Read uint8_t from I2C device 0x40 at register/memory address 0x1234
  [[maybe_unused]] uint8_t uint8_read = cyf::i2c::wide::Read<uint8_t>(Wire, 0x40, 0x1234);

  // Read uint16_t from I2C device with address 0x40 and register/memory address 0x1234
  [[maybe_unused]] uint16_t uint16_read = cyf::i2c::wide::Read<uint16_t>(Wire, 0x40, 0x1234);

  // Read uint32_t from I2C device with address 0x40 and register/memory address 0x1234
  [[maybe_unused]] uint32_t uint32_read = cyf::i2c::wide::Read<uint32_t>(Wire, 0x40, 0x1234);

  // Read int32_t from I2C device with address 0x40 and register/memory address 0x1234
  [[maybe_unused]] int32_t int32_read = cyf::i2c::wide::Read<int32_t>(Wire, 0x40, 0x1234);

  // Read buffer from I2C device with address 0x40 and register/memory address 0x1234
  uint8_t buffer_read[3] = {0};
  cyf::i2c::wide::Read(Wire, 0x40, 0x1234, buffer_read, sizeof(buffer_read));

  // Write uint8_t to I2C device with address 0x40 and register/memory address 0x1234
  uint8_t uint8_write = 0x10;
  cyf::i2c::wide::Write(Wire, 0x40, 0x1234, uint8_write);

  // Write uint16_t to I2C device with address 0x40 and register/memory address 0x1234
  uint16_t uint16_write = 0x5678;
  cyf::i2c::wide::Write(Wire, 0x40, 0x1234, uint16_write);

  // Write uint32_t to I2C device with address 0x40 and register/memory address 0x1234
  uint32_t uint32_write = 11223344;
  cyf::i2c::wide::Write(Wire, 0x40, 0x1234, uint32_write);

  // Write int32_t to I2C device with address 0x40 and register/memory address 0x1234
  int32_t int32_write = -11223344;
  cyf::i2c::wide::Write(Wire, 0x40, 0x1234, int32_write);

  // Write buffer to I2C device with address 0x40 and register/memory address 0x1234
  uint8_t buffer_write[3] = {0x10, 0x20, 0x30};
  cyf::i2c::wide::Write(Wire, 0x40, 0x1234, buffer_write, sizeof(buffer_write));
}

void loop() {}
```

该示例不输出串口信息：所有调用正常返回即表示事务成功。未连接设备时，首次失败检查会调用 `abort()` 并中止 sketch。

## 寻址与失败行为

- `i2c_address` 为 **7 位** I2C 设备地址；`addr` 为 **16 位**寄存器/内存地址，按 `[addr >> 8][addr & 0xFF]`（高字节在前）在载荷之前发送。若设备使用 8 位寄存器地址，请使用 `cyf/i2c.h`。
- `Write` 在一次传输中发送 `[addr_hi][addr_lo][data...]`；`Read` 先写入两字节地址并 `endTransmission()`，再 `requestFrom(i2c_address, length)` 读取 `length` 字节。
- **不返回错误**：`endTransmission()` 非零或 `requestFrom()` 返回字节数不足时，`internal::Check()` 调用 `abort()`。
- **零字节读取风险**：若 `wire.readBytes()` 持续返回 `0`，读取循环不会终止。调用读取前请确认总线与设备正常。
- **类型化传输是原始内存拷贝**：按主机字节序传输 `sizeof(T)` 字节，包含结构体填充。跨设备交换多字节值或结构体时，双方须核对字节序与对齐方式。

## API

函数位于命名空间 `cyf::i2c::wide`。每个函数提供两个重载：显式传入 `TwoWire& wire`，或使用全局 `Wire`。均为 `inline`。

### 原始字节传输

| 函数 | 签名 | 含义 |
| ---- | ---- | ---- |
| `Read` | `void Read(TwoWire& wire, uint8_t i2c_address, uint16_t addr, uint8_t* data, size_t length)` | 从 16 位寄存器 `addr` 起读取 `length` 字节到 `data` |
| `Read` | `void Read(uint8_t i2c_address, uint16_t addr, uint8_t* data, size_t length)` | 同上，使用 `Wire` |
| `Write` | `void Write(TwoWire& wire, uint8_t i2c_address, uint16_t addr, const uint8_t* data, size_t length)` | 向 16 位寄存器 `addr` 起写入 `length` 字节 |
| `Write` | `void Write(uint8_t i2c_address, uint16_t addr, const uint8_t* data, size_t length)` | 同上，使用 `Wire` |

### 类型化传输

| 函数 | 签名 | 含义 |
| ---- | ---- | ---- |
| `Read<T>` | `T Read(TwoWire& wire, uint8_t i2c_address, uint16_t addr)` | 值初始化 `T` 后读入 `sizeof(T)` 字节 |
| `Read<T>` | `T Read(uint8_t i2c_address, uint16_t addr)` | 同上，使用 `Wire` |
| `Write<T>` | `void Write(TwoWire& wire, uint8_t i2c_address, uint16_t addr, T value)` | 写出 `value` 的 `sizeof(T)` 字节 |
| `Write<T>` | `void Write(uint8_t i2c_address, uint16_t addr, T value)` | 同上，使用 `Wire` |

`Write` 的 `T` 按值传递，因此可直接传入 `static constexpr` 成员等常量而无需类外定义。

## 配置

无宏或编译期选项。总线速率与 SDA/SCL 引脚通过 `TwoWire` 实例配置。

## 平台说明

- **依赖 `<Wire.h>` 与 `ARDUINO`**：需要 `TwoWire` 实现。
- **ESP32 / ESP32-S3**：默认 I2C 引脚不合适时可用 `Wire.begin(sda, scl)` 指定。
- **AVR**：`size_t` 为 16 位；`length` 不应超过 `TwoWire` 缓冲区容量（AVR 默认 32 字节），否则 `requestFrom()` 可能截断。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

- [`examples/i2c/i2c_wide/i2c_wide.ino`](../../../examples/i2c/i2c_wide/i2c_wide.ino) —— 16 位寄存器地址的类型化与原始读写；需要地址为 `0x40` 的外部设备。

## 参见

- [I2C](../i2c/i2c.zh-CN.md) —— 相同接口，使用 8 位寄存器地址
