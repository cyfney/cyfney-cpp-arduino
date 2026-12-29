# CRC8 (`cyf/crc8.h`)

A table-driven 8-bit CRC checksum used by `robust_frame` to detect corruption in framed payloads.

## Table of Contents

- [Quick Start](#quick-start)
- [Algorithm](#algorithm)
- [API](#api)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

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

Output (serial monitor at 115200):

```text
crc=0xC1
```

## Algorithm

`Calculate()` starts with an internal accumulator of `0xFF`, folds each byte through a 256-entry lookup table, and returns the accumulator XOR `0xFF`. An empty input (`size == 0`) returns `0x00`.

The function is deterministic: the same bytes always produce the same checksum. It detects accidental corruption but is not a cryptographic hash.

## API

| Function | Signature | Meaning |
| -------- | --------- | ------- |
| `Calculate` | `inline uint8_t Calculate(const uint8_t* data, size_t size) noexcept` | Returns the 8-bit checksum of `size` bytes starting at `data` |

Precondition: when `size > 0`, `data` must point to `size` readable bytes. `data` may be `nullptr` only when `size == 0`. `cyf::crc8::internal::Lookup()` is an implementation detail and not part of the public API.

## Configuration

No macros or template parameters. The lookup table is a `static constexpr` array inside the header.

## Platform Notes

- **AVR**: the 256-byte table is placed in flash via `PROGMEM` and read with `pgm_read_byte`, so it does not consume SRAM. `<avr/pgmspace.h>` is included only when `__AVR__` is defined.
- **ESP32 / ESP32-S3**: the table resides in flash/rodata and is indexed directly.
- **No dynamic allocation**: header-only, `inline`, `noexcept`, C++11 or later.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

`crc8` has no dedicated sketch; it is exercised indirectly by [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino), which appends the CRC to every frame and verifies it on decode.

## See Also

- [RobustFrame](../robust_frame/robust_frame.md) — framing that combines escaping with this CRC8
- [COBS](../cobs/cobs.md) — framing without integrity checking; can be combined with CRC8
