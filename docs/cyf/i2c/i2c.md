# I2C (`cyf/i2c.h`)

Typed and raw I2C register reads/writes over Arduino `TwoWire`, using 8-bit register/memory addresses.

## Table of Contents

- [Quick Start](#quick-start)
- [Addressing and Failure Behavior](#addressing-and-failure-behavior)
- [API](#api)
  - [Raw Byte Transfers](#raw-byte-transfers)
  - [Typed Transfers](#typed-transfers)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

The complete sketch [`examples/i2c/i2c/i2c.ino`](../../../examples/i2c/i2c/i2c.ino) demonstrates all overloads against a device at 7-bit address `0x40`. Connect such a device (for example an I2C EEPROM or sensor with 8-bit register addressing) before uploading to Arduino UNO:

```cpp
#include <Wire.h>

#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/i2c.h"
#include "cyf/log.h"

void setup() {
  Wire.begin();

  // Read uint8_t from I2C device with address 0x40 and register/memory address 0x10
  [[maybe_unused]] uint8_t uint8_read = cyf::i2c::Read<uint8_t>(Wire, 0x40, 0x10);

  // Read uint16_t from I2C device with address 0x40 and register/memory address 0x12
  [[maybe_unused]] uint16_t uint16_read = cyf::i2c::Read<uint16_t>(Wire, 0x40, 0x12);

  // Read uint32_t from I2C device with address 0x40 and register/memory address 0x10
  [[maybe_unused]] uint32_t uint32_read = cyf::i2c::Read<uint32_t>(Wire, 0x40, 0x10);

  // Read int32_t from I2C device with address 0x40 and register/memory address 0x20
  [[maybe_unused]] int32_t int32_read = cyf::i2c::Read<int32_t>(Wire, 0x40, 0x20);

  // Read buffer from I2C device with address 0x40 and register/memory address 0x10
  uint8_t buffer_read[3] = {0};
  cyf::i2c::Read(Wire, 0x40, 0x10, buffer_read, sizeof(buffer_read));

  // Write uint8_t to I2C device with address 0x40 and register/memory address 0x10
  uint8_t uint8_write = 0x10;
  cyf::i2c::Write(Wire, 0x40, 0x10, uint8_write);

  // Write uint16_t to I2C device with address 0x40 and register/memory address 0x12
  uint16_t uint16_write = 0x1234;
  cyf::i2c::Write(Wire, 0x40, 0x12, uint16_write);

  // Write uint32_t to I2C device with address 0x40 and register/memory address 0x10
  uint32_t uint32_write = 0x12345678;
  cyf::i2c::Write(Wire, 0x40, 0x10, uint32_write);

  // Write int32_t to I2C device with address 0x40 and register/memory address 0x20
  int32_t int32_write = 0x12345678;
  cyf::i2c::Write(Wire, 0x40, 0x20, int32_write);

  // Write buffer to I2C device with address 0x40 and register/memory address 0x10
  uint8_t buffer_write[3] = {0x10, 0x20, 0x30};
  cyf::i2c::Write(Wire, 0x40, 0x10, buffer_write, sizeof(buffer_write));
}

void loop() {}
```

The sketch intentionally produces no serial output: every call that returns normally indicates a successful transaction. With no device attached, the first failed check calls `abort()` and halts the sketch.

## Addressing and Failure Behavior

- `dev_addr` is the **7-bit** I2C device address; `addr` is an **8-bit** register/memory address written as the first data byte after the address phase. For 16-bit register addresses use `cyf/i2c_wide.h`.
- `Write` sends `[addr][data...]` in a single transmission; `Read` writes `[addr]` with `endTransmission()`, then issues `requestFrom(dev_addr, length)` and reads `length` bytes.
- **No error returns**: `internal::Check()` calls `abort()` when `endTransmission()` returns non-zero or `requestFrom()` returns fewer than `length` bytes. There is no retry, timeout parameter, or status code.
- **Zero-byte read hazard**: the read loop advances by `wire.readBytes(...)` until `offset == length`. If `readBytes` returns `0` repeatedly, the loop does not terminate. Ensure the bus and device are functional before requesting reads.
- **Typed transfers are raw memory copies**: `sizeof(T)` bytes are transferred in host byte order, including any struct padding. When exchanging multi-byte values or structs with another device, verify endianness and packing on both sides.

## API

Each function has two overloads: one taking an explicit `TwoWire& wire`, and one using the global `Wire`. All are `inline`.

### Raw Byte Transfers

| Function | Signature | Meaning |
| -------- | --------- | ------- |
| `Read` | `void Read(TwoWire& wire, uint8_t dev_addr, uint8_t addr, uint8_t* data, size_t length)` | Reads `length` bytes starting at register `addr` into `data` |
| `Read` | `void Read(uint8_t dev_addr, uint8_t addr, uint8_t* data, size_t length)` | Same on `Wire` |
| `Write` | `void Write(TwoWire& wire, uint8_t dev_addr, uint8_t addr, const uint8_t* data, size_t length)` | Writes `length` bytes starting at register `addr` |
| `Write` | `void Write(uint8_t dev_addr, uint8_t addr, const uint8_t* data, size_t length)` | Same on `Wire` |

### Typed Transfers

| Function | Signature | Meaning |
| -------- | --------- | ------- |
| `Read<T>` | `T Read(TwoWire& wire, uint8_t dev_addr, uint8_t addr)` | Value-initializes `T` and reads `sizeof(T)` bytes into it |
| `Read<T>` | `T Read(uint8_t dev_addr, uint8_t addr)` | Same on `Wire` |
| `Write<T>` | `void Write(TwoWire& wire, uint8_t dev_addr, uint8_t addr, T value)` | Writes the `sizeof(T)` bytes of `value` |
| `Write<T>` | `void Write(uint8_t dev_addr, uint8_t addr, T value)` | Same on `Wire` |

`T` is passed by value to `Write` so `static constexpr` members and other constants can be used without an out-of-line definition.

## Configuration

No macros or template parameters beyond `T` in the typed overloads. Bus speed and SDA/SCL pins are configured through the `TwoWire` instance (`Wire.begin(...)`, `Wire.setClock(...)`) before calling these functions.

## Platform Notes

- **Requires `<Wire.h>` and `ARDUINO`**: needs a `TwoWire` implementation.
- **ESP32 / ESP32-S3**: call `Wire.begin(sda, scl)` if the default I2C pins are unsuitable.
- **AVR**: `size_t` is 16-bit; keep `length` within the `TwoWire` buffer size (default 32 bytes on AVR) to avoid truncation in `requestFrom()`.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

- [`examples/i2c/i2c/i2c.ino`](../../../examples/i2c/i2c/i2c.ino) — typed and raw reads/writes at 8-bit register addresses; requires an external device at `0x40`.

## See Also

- [I2C Wide](../i2c_wide/i2c_wide.md) — same API with 16-bit register addresses
