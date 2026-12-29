# ByteBuffer (`cyf/byte_buffer.h`)

A heap-allocated, movable byte buffer with explicit ownership. Storage is allocated on the heap, owned exclusively by the object, and freed on destruction.

## Table of Contents

- [Quick Start](#quick-start)
- [Ownership and Error Handling](#ownership-and-error-handling)
- [API](#api)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/byte_buffer.h"

void setup() {
  Serial.begin(115200);

  cyf::ByteBuffer buf(16);
  if (buf.buffer() != nullptr) {
    for (size_t i = 0; i < buf.size(); ++i) {
      buf[i] = static_cast<uint8_t>(i);
    }
    Serial.println(buf.size());
    Serial.println(buf[3], DEC);
  }
}

void loop() {}
```

Output (serial monitor at 115200):

```text
16
3
```

## Ownership and Error Handling

- **Exclusive ownership**: `ByteBuffer` owns the `malloc`'d block and frees it in the destructor. Copy construction and copy assignment are deleted; moving transfers ownership and leaves the source empty (`buffer() == nullptr`, `size() == 0`).
- **No allocation checks**: the constructor and `Resize()` do not check whether `malloc`/`realloc` succeeded. Check `buffer() != nullptr` before use, especially on AVR with 2 KB of SRAM.
- **`Resize()` failure hazard**: `Resize(size)` assigns the `realloc` result directly to `buffer_` and always sets `size_ = size`. If `realloc` fails and returns `nullptr`, the previous block is lost (not freed) and `size()` no longer reflects `buffer()`. Treat `Resize()` as requiring success; for fixed-capacity storage prefer `FixedBuffer`.
- **Unchecked subscripting**: `operator[]` performs no bounds check; the caller must ensure `pos < size()` and `buffer() != nullptr`.
- **No initialization**: allocated bytes are not zeroed.

## API

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| Constructor | `explicit ByteBuffer(size_t size) noexcept` | Allocates `size` bytes with `malloc`; check `buffer()` |
| Destructor | `~ByteBuffer() noexcept` | Frees the owned block if non-null |
| Move constructor | `ByteBuffer(ByteBuffer&& other) noexcept` | Transfers ownership; `other` becomes empty |
| Move assignment | `ByteBuffer& operator=(ByteBuffer&& other) noexcept` | Frees the current block, then transfers ownership; self-assignment is safe |
| `Resize()` | `void Resize(size_t size)` | Calls `realloc` and updates `size()`; requires success |
| `buffer()` | `uint8_t* buffer() noexcept` (and `const` overload) | Raw pointer, `nullptr` if allocation failed or after move |
| `data()` | `uint8_t* data() noexcept` (and `const` overload) | Alias of `buffer()` |
| `size()` | `size_t size() const noexcept` | Requested byte count |
| `operator[]` | `uint8_t& operator[](size_t pos) noexcept` (and `const` overload) | Unchecked element access; precondition `pos < size()` |

Copy construction and copy assignment are deleted.

## Configuration

No macros or template parameters; the size is a runtime argument to the constructor and `Resize()`.

## Platform Notes

- **Dynamic allocation**: uses `<stdlib.h>` (`malloc`/`realloc`/`free`). On AVR the heap shares SRAM with the stack; fragmentation and allocation failure are realistic. Prefer `FixedBuffer` or `Array` when the maximum size is known at compile time.
- **C++11**: move semantics require C++11 or later.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

`ByteBuffer` has no dedicated sketch; it is a general-purpose heap buffer available to application code. For fixed-capacity, allocation-free alternatives used by the bundled examples, see [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) and [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino).

## See Also

- [FixedBuffer](../fixed_buffer/fixed_buffer.md) — fixed-capacity, allocation-free buffer
- [Array](../array/array.md) — fixed-size inline array
- [BufferView](../buffer_view/buffer_view.md) — non-owning view over external bytes
