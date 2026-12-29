# RobustFrame (`cyf/robust_frame.h`)

A binary framing codec using `0xAA` / `0x55` header and footer bytes, byte escaping, and a CRC8 checksum to detect corruption and resynchronize after a damaged stream.

## Table of Contents

- [Quick Start](#quick-start)
- [Frame Format](#frame-format)
- [API](#api)
  - [Encoder](#encoder)
  - [Decoder](#decoder)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

Compile and upload the complete round-trip sketch [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) to Arduino UNO, then open the Serial Monitor at **115200 baud**:

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/log.h"
#include "cyf/robust_frame.h"

namespace {
constexpr size_t kMaxPayloadSize = 20;
cyf::robust_frame::Decoder<kMaxPayloadSize> g_decoder;
}  // namespace

void setup() {
  Serial.begin(115200);
  CLOGI("Robust Frame Example");
  randomSeed(analogRead(0));
}

void loop() {
  static uint32_t s_count = 0;
  CLOGI("---");
  CLOGI("count: %" PRIu32, s_count++);

  const size_t data_length = random(1, kMaxPayloadSize);
  CLOGI("data length: %u", data_length);
  uint8_t data[data_length] = {0};
  {
    String data_str;
    for (size_t i = 0; i < data_length; ++i) {
      data[i] = random(0xFF);
      data_str += "0x";
      data_str += String(data[i], HEX);
      data_str += " ";
    }

    CLOGI("data: %s", data_str.c_str());
  }

  auto frame = cyf::robust_frame::Encode<kMaxPayloadSize>(data, data_length);
  if (frame.size() == 0) {
    CLOGE("Error: encode failed");
    while (true);
  }
  size_t index = 0;
  bool got_decoded_data = false;

  for (; index < frame.size(); index++) {
    auto decoded_data = g_decoder.Decode(frame[index]);

    if (decoded_data.data() != nullptr) {
      if (got_decoded_data) {
        CLOGE("Error: got decoded data twice");
        while (true)
          ;
      }

      got_decoded_data = true;

      if (decoded_data.length() != data_length) {
        CLOGE("Error: data length mismatch");
        while (true)
          ;
      }

      if (0 != memcmp(data, decoded_data.data(), decoded_data.length())) {
        CLOGE("Error: data mismatch");
        while (true)
          ;
      }
    }
  }

  if (index != frame.size()) {
    CLOGE("Error: incomplete frame");
    while (true);
  }

  if (!got_decoded_data) {
    CLOGE("Error: no decoded data");
    while (true);
  }

  CLOGI("Success");

  delay(1000);
}
```

Output on Arduino UNO (payload bytes are random):

```text
00.00.00.000 I robust_frame.ino:12 setup] Robust Frame Example
00.00.00.001 I robust_frame.ino:18 loop] ---
00.00.00.004 I robust_frame.ino:19 loop] count: 0
00.00.00.008 I robust_frame.ino:22 loop] data length: 16
00.00.00.017 I robust_frame.ino:33 loop] data: 0xa2 0x6b 0x60 ...
00.00.00.024 I robust_frame.ino:77 loop] Success
```

## Frame Format

```text
0xAA [escaped payload] [escaped CRC8] 0x55
```

- **Header / footer**: `0xAA` starts a frame, `0x55` ends it.
- **Escaping**: any occurrence of `0xAA`, `0x55`, or `0xDB` in the payload or CRC is prefixed with `0xDB`, and the escaped byte is XORed with `0x20`. Therefore the frame body never contains a bare header or footer byte.
- **CRC8**: computed over the unescaped payload by `cyf::crc8::Calculate()`, then escaped and appended before the footer.
- **Worst-case size**: `MaxEncodedLength(n) = 1 + (n + 1) * 2 + 1`, i.e. header + up to 2 bytes per payload/CRC byte + footer. Allocate at least this many bytes for the buffer overload.
- **Decoder state machine**: `kSyncHeader` → `kCollectData` / `kUnescape` → `kFrameParsed`. On a CRC mismatch, an invalid escape, an unexpected header, or an overflow, the decoder resets and resynchronizes on the next `0xAA`. No error code is exposed; a corrupted frame simply produces no `BufferView`.
- **Minimum payload**: the decoder requires at least two unescaped bytes (payload + CRC) before accepting a footer, so an empty payload is not decoded.

## API

### Encoder

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| `MaxEncodedLength` | `constexpr inline size_t MaxEncodedLength(size_t data_length) noexcept` | Upper bound on encoded frame size, including header and footer |
| `Encode` (buffer) | `inline size_t Encode(const uint8_t* data, size_t length, uint8_t* out_buffer, size_t out_capacity) noexcept` | Writes the frame into `out_buffer`; returns frame length, or `0` if `data`/`out_buffer` is null or capacity is insufficient |
| `Encode` (FixedBuffer) | `template <size_t MaxPayloadSize> inline FixedBuffer<uint8_t, MaxEncodedLength(MaxPayloadSize)> Encode(const uint8_t* data, size_t length) noexcept` | Returns a stack `FixedBuffer` whose `size()` is the frame length; empty if `length > MaxPayloadSize` |
| `Encode` (Stream) | `inline void Encode(const uint8_t* data, size_t length, Stream& stream) noexcept` (Arduino only) | Writes header, escaped payload, escaped CRC, and footer directly to a `Stream` |

`MaxPayloadSize` in the template overload must be `> 0` (`static_assert`). The `Stream` overload requires `<Stream.h>` and does not check for write failures.

### Decoder

```cpp
template <size_t MaxPayloadSize>
class Decoder {
 public:
  Decoder() noexcept = default;
  void Reset() noexcept;
  BufferView Decode(uint8_t byte) noexcept;
};
```

- `Decode(byte)` consumes one byte and returns a `BufferView` with non-null `data()` only when a complete, CRC-valid frame has arrived. The view points into the decoder's internal `FixedBuffer<uint8_t, MaxPayloadSize + 1>` and is valid only until the next `Decode()` call — copy the payload if it must outlive that call.
- `Reset()` abandons any partial frame and returns to `kSyncHeader`.
- `MaxPayloadSize` must be `> 0` (`static_assert`). The decoder is non-copyable.

## Configuration

| Parameter | Meaning | Constraint |
| --------- | ------- | ---------- |
| `MaxPayloadSize` | Largest accepted payload, in bytes | `> 0`, enforced by `static_assert` on both `Encode<MaxPayloadSize>` and `Decoder<MaxPayloadSize>` |

The decoder's internal buffer is `MaxPayloadSize + 1` bytes (one extra byte for the CRC).

## Platform Notes

- **`Stream` overload**: `Encode` can write directly to a `Stream`; the buffer and `FixedBuffer` overloads and `Decoder` do not use `Stream`.
- **No dynamic allocation**: all buffers are caller-owned or inline in the object. On AVR, size `MaxPayloadSize` with SRAM/stack headroom in mind.
- **CRC table in flash on AVR**: `crc8.h` places its 256-byte table in `PROGMEM`.
- **C++11**: `constexpr` and `static_assert` require C++11 or later.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

- [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) — generates random payloads of length `1..19`, encodes with `Encode<20>()`, feeds every byte to `Decoder<20>`, and verifies length and byte-for-byte equality.

## See Also

- [COBS](../cobs/cobs.md) — alternative framing using a single `0x00` delimiter without escaping or CRC
- [CRC8](../crc8/crc8.md) — checksum used by this module
- [BufferView](../buffer_view/buffer_view.md) — return type of `Decode()`
- [FixedBuffer](../fixed_buffer/fixed_buffer.md) — stack buffer returned by the template `Encode` overload
