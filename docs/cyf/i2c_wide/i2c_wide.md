# I2C Wide (`cyf/i2c_wide.h`)

Typed and raw I2C register reads/writes over Arduino `TwoWire`, using 16-bit register/memory addresses sent high byte first.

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

The complete sketch [`examples/i2c/i2c_wide/i2c_wide.ino`](../../../examples/i2c/i2c_wide/i2c_wide.ino) demonstrates all overloads against a device at 7-bit address `0x40` using 16-bit register `0x1234`. Connect such a device before uploading to Arduino UNO:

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

The sketch produces no serial output: all calls returning normally indicate successful transactions. With no device attached, the first failed check calls `abort()` and halts the sketch.

## Addressing and Failure Behavior

- `i2c_address` is the **7-bit** I2C device address; `addr` is a **16-bit** register/memory address transmitted as `[addr >> 8][addr & 0xFF]` (high byte first) before payload bytes. For 8-bit register addresses use `cyf/i2c.h`.
- `Write` sends `[addr_hi][addr_lo][data...]` in a single transmission; `Read` writes the two address bytes with `endTransmission()`, then issues `requestFrom(i2c_address, length)` and reads `length` bytes.
- **No error returns**: `internal::Check()` calls `abort()` when `endTransmission()` returns non-zero or `requestFrom()` returns fewer than `length` bytes.
- **Zero-byte read hazard**: if `wire.readBytes()` repeatedly returns `0`, the read loop does not terminate. Ensure the bus and device are functional before requesting reads.
- **Typed transfers are raw memory copies**: `sizeof(T)` bytes are transferred in host byte order, including struct padding. Verify endianness and packing when talking to another device.

## API

Functions live in namespace `cyf::i2c::wide`. Each has two overloads: one taking an explicit `TwoWire& wire`, and one using the global `Wire`. All are `inline`.

### Raw Byte Transfers

| Function | Signature | Meaning |
| -------- | --------- | ------- |
| `Read` | `void Read(TwoWire& wire, uint8_t i2c_address, uint16_t addr, uint8_t* data, size_t length)` | Reads `length` bytes starting at 16-bit register `addr` into `data` |
| `Read` | `void Read(uint8_t i2c_address, uint16_t addr, uint8_t* data, size_t length)` | Same on `Wire` |
| `Write` | `void Write(TwoWire& wire, uint8_t i2c_address, uint16_t addr, const uint8_t* data, size_t length)` | Writes `length` bytes starting at 16-bit register `addr` |
| `Write` | `void Write(uint8_t i2c_address, uint16_t addr, const uint8_t* data, size_t length)` | Same on `Wire` |

### Typed Transfers

| Function | Signature | Meaning |
| -------- | --------- | ------- |
| `Read<T>` | `T Read(TwoWire& wire, uint8_t i2c_address, uint16_t addr)` | Value-initializes `T` and reads `sizeof(T)` bytes into it |
| `Read<T>` | `T Read(uint8_t i2c_address, uint16_t addr)` | Same on `Wire` |
| `Write<T>` | `void Write(TwoWire& wire, uint8_t i2c_address, uint16_t addr, T value)` | Writes the `sizeof(T)` bytes of `value` |
| `Write<T>` | `void Write(uint8_t i2c_address, uint16_t addr, T value)` | Same on `Wire` |

`T` is passed by value to `Write` so `static constexpr` members and other constants can be used without an out-of-line definition.

## Configuration

No macros or build options. Bus speed and SDA/SCL pins are configured through the `TwoWire` instance before calling these functions.

## Platform Notes

- **Requires `<Wire.h>` and `ARDUINO`**: needs a `TwoWire` implementation.
- **ESP32 / ESP32-S3**: call `Wire.begin(sda, scl)` if the default I2C pins are unsuitable.
- **AVR**: `size_t` is 16-bit; keep `length` within the `TwoWire` buffer size (default 32 bytes on AVR) to avoid truncation in `requestFrom()`.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

- [`examples/i2c/i2c_wide/i2c_wide.ino`](../../../examples/i2c/i2c_wide/i2c_wide.ino) — typed and raw reads/writes at 16-bit register addresses; requires an external device at `0x40`.

## See Also

- [I2C](../i2c/i2c.md) — same API with 8-bit register addresses
