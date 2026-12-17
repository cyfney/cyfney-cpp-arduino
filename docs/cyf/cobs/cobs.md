# COBS (`cyf/cobs.h`)

Consistent Overhead Byte Stuffing (COBS) encoding with a `0x00` frame delimiter: turns arbitrary binary payloads into byte streams that contain no interior `0x00`, so frames can be delimited by a single delimiter byte at a fixed overhead of at most one byte per 254 payload bytes.

## Table of Contents

- [Quick Start](#quick-start)
- [How It Works](#how-it-works)
  - [Code Bytes](#code-bytes)
  - [Framing](#framing)
  - [Worst-Case Size](#worst-case-size)
- [API](#api)
  - [`MaxEncodedLength`](#maxencodedlength)
  - [`Encode`](#encode)
  - [`ErrorCode`](#errorcode)
  - [`Decoder`](#decoder)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

```cpp
#include "cyf.h"  // Always include the root header first (Arduino library discovery)
#include "cyf/cobs.h"

void setup() {
  Serial.begin(115200);

  const uint8_t payload[3] = {0x01, 0x00, 0x02};
  uint8_t frame[cyf::cobs::MaxEncodedLength(sizeof(payload))];

  const size_t n = cyf::cobs::Encode(payload, sizeof(payload), frame, sizeof(frame));

  cyf::cobs::Decoder<8> decoder;
  cyf::BufferView decoded(nullptr, 0);
  for (size_t i = 0; i < n; ++i) {
    const cyf::BufferView result = decoder.Decode(frame[i]);
    if (result.data() != nullptr) {
      decoded = result;
    }
  }

  Serial.print("frame length: ");
  Serial.println(n);
  Serial.print("decoded length: ");
  Serial.println(decoded.size());
}

void loop() {}
```

Output (serial monitor at 115200):

```text
frame length: 5
decoded length: 3
```

The encoded frame is `02 01 02 02 00`: the leading `02` says "two bytes until the next zero", the trailing `00` is the frame delimiter.

## How It Works

### Code Bytes

COBS splits the payload into groups. Each group is preceded by a one-byte **code** equal to the number of bytes up to and including the following zero:

- Code `0x01` means an empty group (the source byte was `0x00`).
- Code `0x02` means one data byte followed by a zero.
- Code `0xFF` means 254 consecutive non-zero bytes, with **no** implied zero after them. This is the only case where no zero is inserted between groups.

Zeros in the payload are never written to the output; they are represented by the code byte that terminates the preceding group. A trailing group whose data ends the payload is closed by a final code byte, so an empty payload encodes as a single `0x01`.

### Framing

This module appends one `0x00` byte after the encoded block. Because the encoded block never contains `0x00`, the delimiter is unambiguous: it can only be a frame boundary, and consecutive delimiters represent idle time. `Decoder` feeds one byte at a time and returns a `BufferView` into its internal buffer when a complete frame is available. The view stays valid until the next completed frame.

### Worst-Case Size

For a payload of `n` bytes, COBS adds at most `ceil(n / 254)` code bytes. To avoid a runtime division, `MaxEncodedLength(n)` uses the shift-based upper bound `n + (n >> 7) + 2` (dividing by 128 instead of 254). Since 254 is not a power of two, this is conservative: `n >> 7` is never smaller than `n / 254`, and the overallocation is at most about 0.4%. Allocate that many bytes and `Encode` can never overflow the output buffer.

| Payload bytes | Max frame bytes |
| ------------- | --------------- |
| 0 | 2 |
| 1 | 3 |
| 253 | 256 |
| 254 | 257 |
| 255 | 258 |
| 508 | 513 |

## API

All functions are `inline` and `noexcept` where applicable. Nothing throws or allocates.

### `MaxEncodedLength`

```cpp
constexpr inline size_t MaxEncodedLength(size_t data_length) noexcept;
```

Upper bound on the encoded frame length for a payload of `data_length` bytes, including the delimiter. Implemented as `data_length + (data_length >> 7) + 2`: a division-free, slightly conservative bound (`>> 7` divides by 128, which never underestimates `n / 254`). `constexpr`, so it can size a stack array or appear in a `static_assert`.

### `Encode`

Three overloads are provided; all produce the same bytes.

```cpp
// Emit bytes through a callback (platform-independent), delimiter included.
using WriteCallback = void (*)(const uint8_t* bytes, size_t length, void* context);
inline void Encode(const uint8_t* data, size_t length, WriteCallback write,
                   void* context) noexcept;

// Write into a caller-owned buffer. Returns bytes written, or 0 on invalid input
// or insufficient capacity. Requires out_capacity >= MaxEncodedLength(length).
inline size_t Encode(const uint8_t* data, size_t length, uint8_t* out_buffer,
                     size_t out_capacity) noexcept;

// Stack-allocated FixedBuffer; size() is the frame length.
template <size_t MaxPayloadSize>
inline FixedBuffer<uint8_t, MaxEncodedLength(MaxPayloadSize)> Encode(
    const uint8_t* data, size_t length) noexcept;
```

- `data` may be `nullptr` only when `length == 0` (an empty payload is legal and encodes as `01 00`).
- The callback overload writes group by group using a stack buffer sized at runtime to `min(length, 254) + 1` bytes (via a comparison, no division), so it needs no full-frame buffer and short payloads use less stack. This is a variable-length array (VLA), a GCC/Clang extension supported by avr-g++; it is not standard C++. `write` may be called several times per frame; the final call carries the trailing delimiter. `context` is passed through untouched. It emits nothing when `write == nullptr` or when `data == nullptr && length > 0`.
- The buffer overload returns `0` rather than overflowing when capacity is too small. Check the return value before consuming `out_buffer`.
- The template overload returns an empty buffer if `length > MaxPayloadSize`. `MaxPayloadSize` must be greater than zero (`static_assert`).

### `ErrorCode`

```cpp
enum class ErrorCode : uint8_t {
  kNone = 0,
  kBufferOverflow,  // payload exceeds MaxPayloadSize
  kTruncatedFrame,  // delimiter arrived before a group's data was complete
};
```

### `Decoder`

```cpp
template <size_t MaxPayloadSize>
class Decoder {
 public:
  constexpr Decoder() noexcept = default;
  constexpr ErrorCode error() const noexcept;
  void reset_error() noexcept;
  BufferView Decode(uint8_t byte) noexcept;
};
```

`Decode` consumes one byte and returns a `BufferView` with non-null `data()` exactly when a frame has been completed by that byte; otherwise it returns `{nullptr, 0}`. The returned view points into the decoder's internal `FixedBuffer<uint8_t, MaxPayloadSize>` and is valid only until the next `Decode()` call — copy the payload if it must outlive that call.

`Decoder` is a literal type: the default constructor and `error()` are `constexpr`, so a decoder can be constructed and queried at compile time:

```cpp
constexpr cyf::cobs::Decoder<8> decoder{};
static_assert(decoder.error() == cyf::cobs::ErrorCode::kNone, "");
```

This requires `decoded_` to be zero-initialized, so constructing a decoder always clears its payload buffer.

Resynchronization rules:

- `0x00` outside a frame is idle and produces no output.
- A frame is accepted only when its final group is complete; a truncated frame (delimiter arriving before all data bytes of a group) is discarded and sets `kTruncatedFrame`.
- A payload longer than `MaxPayloadSize` overflows the internal buffer, discards the frame, restarts from the next byte, and sets `kBufferOverflow`.
- The delimiter is checked before the code-byte state, so even a corrupted code byte cannot swallow a delimiter. Any of the following damage is discarded at the next delimiter, leaving the following frame intact: a truncated group, a delimiter injected into payload data, an oversized code byte (e.g. `0xFF` declaring 254 bytes), an undersized code byte, leading garbage bytes, and consecutive corrupt frames.
- COBS provides framing, not integrity checking. A corrupt payload that still forms a structurally valid frame is delivered as-is; only structural damage is detected. Add a checksum in the payload if content verification is required.

`error()` is a property-style accessor for the current error code. An error stays set until `reset_error()` or the next successfully completed frame; idle delimiters neither create nor clear an error. Check it when `Decode` returns `{nullptr, 0}` to distinguish an in-progress frame from a discarded one. A fresh `Decoder` starts with `kNone`.

`reset_error()` clears the error code. Discarded frames are already abandoned internally by `Decode`, so clearing the error is all that is needed to resume.

`Decoder` is non-copyable. `MaxPayloadSize` must be greater than zero (`static_assert`).

## Configuration

There are no macros or build flags. Configuration is entirely through the `MaxPayloadSize` template parameter of `Encode<MaxPayloadSize>` and `Decoder<MaxPayloadSize>`:

| Parameter | Meaning | Constraint |
| --------- | ------- | ---------- |
| `MaxPayloadSize` | largest accepted payload, in bytes | must be `> 0` |

Pick `MaxPayloadSize` as the largest payload you ever send; it determines the decoder's RAM footprint (`MaxPayloadSize` bytes) and the stack buffer of the `Encode` template overload (`MaxEncodedLength(MaxPayloadSize)` bytes).

## Platform Notes

- **No dynamic allocation**: `Encode` uses either the caller's buffer, a runtime-sized stack group buffer (callback overload, at most 255 bytes), or a stack `FixedBuffer`. `Decoder` stores its payload buffer inside the object.
- **VLA extension**: the callback overload declares a variable-length array sized from `length`; this compiles under GCC/Clang/avr-g++ but is not ISO C++. Use the buffer or `FixedBuffer` overload on compilers without VLA support.
- **Platform-independent**: the header no longer references `Stream` or any Arduino-only type, so all overloads behave identically on AVR, ESP32 and host builds. Bridge to a `Stream` by writing a small callback that forwards `write(bytes, length)` to `stream.write(bytes, length)`.
- **AVR**: a 255-byte stack buffer plus the default 256-byte log format buffer must fit alongside local variables; keep `MaxPayloadSize` modest on devices with 2 KB of SRAM. The self-test sketch uses `260` and compiles within about 1.1 KB of globals.
- **C++11**: requires `constexpr`, `static_assert`, in-class member initializers and `noexcept`; compiles warning-free with `-Wall -Wextra`.
- **Include order**: include `"cyf.h"` before `"cyf/cobs.h"` so Arduino's library discovery links this library.
- **Not error-detecting**: COBS provides framing, not integrity checking. Add a CRC (for example `cyf/crc8.h`) to the payload before encoding if corruption must be detected.

## Examples

The self-test sketch [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) exercises all three encode overloads plus boundary lengths (0, 1, 253, 254, 255, 256), five payload patterns, truncated frames, back-to-back frames, and error-code checks (`kTruncatedFrame`, `kBufferOverflow`, clearing via `reset_error()` and successful frames). It also injects six kinds of corruption (truncated group, injected delimiter, oversized/undersized code byte, leading garbage, repeated corruption) and verifies that the next valid frame still decodes correctly. Its callback forwards into a buffer through `context`, so the test has no `Stream` dependency. It prints `PASS` or `FAIL` to the serial monitor every two seconds.

## See Also

- [Module documentation standard](../../README.md)
- `src/cyf/robust_frame.h` — alternative framing using header/footer bytes, escaping and CRC8 (documentation pending)
- `src/cyf/crc8.h` — CRC8 checksum that can be layered inside a COBS frame (documentation pending)
- `src/cyf/fixed_buffer.h` — stack buffer returned by the template `Encode` overload (documentation pending)
