# BufferView (`cyf/buffer_view.h`)

A non-owning, read-only view over a byte range. It is the return type of the incremental frame decoders in `cobs` and `robust_frame`.

## Table of Contents

- [Quick Start](#quick-start)
- [Semantics](#semantics)
- [API](#api)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/buffer_view.h"

void setup() {
  Serial.begin(115200);

  const uint8_t payload[3] = {0x11, 0x22, 0x33};
  cyf::BufferView view(payload, sizeof(payload));

  if (view.data() != nullptr) {
    Serial.print("length=");
    Serial.println(view.length());
    Serial.println(view.data()[0], HEX);
  }
}

void loop() {}
```

Output (serial monitor at 115200):

```text
length=3
11
```

## Semantics

- **Non-owning**: `BufferView` stores only a pointer and a length. It never allocates, copies, or frees the bytes it refers to. The caller must keep the underlying storage alive for as long as the view is used.
- **Read-only**: `data()` returns `const uint8_t*`. There is no mutable overload.
- **No validity check**: the constructor does not assert that `data` is non-null when `length > 0`. Check `data() != nullptr` before dereferencing.
- **Decoder return convention**: `Decode()` returns `{nullptr, 0}` when no frame is ready, and a view into the decoder's internal buffer when a frame completes. That view is valid only until the next `Decode()` call; copy the bytes if they must outlive it. See `CheckRoundTrip()` in [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) for this pattern.
- **`constexpr` literal type**: can be constructed and queried at compile time.

## API

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| Constructor | `constexpr BufferView(const uint8_t* data, size_t length) noexcept` | Wraps an existing byte range; no copy |
| `data()` | `const uint8_t* data() const noexcept` | Start of the range, or `nullptr` for an empty view |
| `length()` | `size_t length() const noexcept` | Number of bytes in the range |
| `size()` | `size_t size() const noexcept` | Alias of `length()` |

## Configuration

No macros or template parameters.

## Platform Notes

- **Includes only `<stddef.h>` and `<stdint.h>`**.
- **C++11**: `constexpr` requires C++11 or later; `-fno-exceptions` and `-fno-rtti` are supported.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

`BufferView` is used indirectly by the frame decoder examples rather than demonstrated standalone:

- [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) — `CheckRoundTrip()` and the resynchronization tests inspect `BufferView::data()`, `size()`, and `length()`.
- [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) — `loop()` checks `decoded_data.data()` and `decoded_data.length()` after each `Decode()` call.

## See Also

- [COBS](../cobs/cobs.md) — decoder returning `BufferView`
- [RobustFrame](../robust_frame/robust_frame.md) — decoder returning `BufferView`
