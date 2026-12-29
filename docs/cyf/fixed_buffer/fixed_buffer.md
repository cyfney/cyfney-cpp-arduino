# FixedBuffer (`cyf/fixed_buffer.h`)

A fixed-capacity buffer whose storage lives inside the object (stack or static storage), with a runtime length up to `Capacity`. No dynamic allocation.

## Table of Contents

- [Quick Start](#quick-start)
- [Memory Model](#memory-model)
- [API](#api)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/fixed_buffer.h"

void setup() {
  Serial.begin(115200);

  cyf::FixedBuffer<uint8_t, 8> buf;
  buf.PushBack(0x11);
  const uint8_t extra[2] = {0x22, 0x33};
  buf.Append(extra, sizeof(extra));

  Serial.print("size=");
  Serial.println(buf.size());
  Serial.print("first=0x");
  Serial.println((unsigned)buf[0], HEX);
}

void loop() {}
```

Output (serial monitor at 115200):

```text
size=3
first=0x11
```

## Memory Model

- **Inline storage**: `T data_[Capacity]` is a member of the object; `sizeof(FixedBuffer<T, Capacity>) == Capacity * sizeof(T) + sizeof(size_t)` (plus any alignment padding). Copying the object copies both the elements and the current length.
- **Two constructors**: `FixedBuffer()` leaves the raw storage uninitialized and sets `size_ = 0`; `FixedBuffer(ZeroInitTag)` zero-initializes the storage and is `constexpr`, used by decoders that need a compile-time constant object. Read only elements in `[0, size())`.
- **Length vs. capacity**: `capacity()` is a compile-time constant; `size()` is the current number of valid elements and is always `<= capacity()`. `Resize()` changes only `size()`, never initializes new elements.
- **Unchecked access**: `operator[]` and `at()` perform no bounds check. The caller must ensure `pos < size()`.

## API

All members are `inline` and `noexcept`; `capacity()` is `static constexpr`.

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| `ZeroInitTag` | `struct ZeroInitTag {}` | Tag selecting the `constexpr` zero-initializing constructor |
| Constructors | `FixedBuffer() noexcept`; `constexpr FixedBuffer(ZeroInitTag) noexcept` | Empty buffer; the tag variant also zeroes storage |
| `capacity()` | `static constexpr size_t capacity() noexcept` | Compile-time capacity |
| `data()` | `T* data() noexcept` (and `const` overload) | Raw storage pointer |
| `size()` | `size_t size() const noexcept` | Current valid element count |
| `empty()` / `full()` | `bool empty() const noexcept` / `bool full() const noexcept` | `size() == 0` / `size() == Capacity` |
| `begin()` / `end()` | `iterator` / `const_iterator` | Pointer range over `[0, size())`, usable in range-based `for` |
| `operator[]` / `at()` | `T&` (and `const` overloads) | Unchecked access; precondition `pos < size()` |
| `Resize()` | `bool Resize(size_t size) noexcept` | Sets `size()` if `size <= Capacity`; returns `false` and leaves state unchanged otherwise |
| `PushBack()` | `bool PushBack(const T& value) noexcept` | Appends one element; returns `false` when full |
| `Append()` | `bool Append(const T* data, size_t count) noexcept` | Appends `count` elements atomically; returns `false` if `data == nullptr` or `count > Capacity - size()`. On failure no element is written |
| `Clear()` | `void Clear() noexcept` | Sets `size()` to `0`; does not erase the underlying bytes |

Type aliases: `value_type`, `iterator` (`T*`), `const_iterator` (`const T*`).

## Configuration

| Parameter | Meaning | Constraint |
| --------- | ------- | ---------- |
| `T` | Element type | Copy-assignable for `PushBack`/`Append` |
| `Capacity` | Maximum element count | Must be `> 0`, enforced by `static_assert` |

## Platform Notes

- **No dynamic allocation**: storage is part of the object. On AVR, a large `FixedBuffer` consumes RAM at the point of definition; size it with the stack and SRAM headroom in mind.
- **C++11**: requires `constexpr`, `static_assert`, `noexcept`.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

`FixedBuffer` is used by the frame codecs and exercised indirectly by their sketches:

- [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) — `Encode<MaxPayloadSize>()` returns a stack `FixedBuffer` holding the encoded frame; `Decoder` keeps its payload in one internally.
- [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) — `Encode<kMaxPayloadSize>()` returns a `FixedBuffer` iterated byte by byte.

## See Also

- [Array](../array/array.md) — fixed-size array with inline `data` member and no length field
- [ByteBuffer](../byte_buffer/byte_buffer.md) — heap-allocated buffer with runtime capacity
- [BufferView](../buffer_view/buffer_view.md) — non-owning view over external bytes
