# Fifo (`cyf/fifo.h`)

A single-threaded ring buffer with inline storage and an optional overwrite mode. Its core API mirrors `cyf::lockfree::spsc::Fifo`; the extras (overwrite, `Peek`, `Consume`, random access, `Clear`) are additions on top.

## Table of Contents

- [Quick Start](#quick-start)
- [How It Works](#how-it-works)
- [API](#api)
  - [Core API](#core-api)
  - [Extras](#extras)
  - [Queries](#queries)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

Compile and upload the complete demo [`examples/fifo/fifo/fifo.ino`](../../../examples/fifo/fifo/fifo.ino) to Arduino UNO, then open the Serial Monitor at **115200 baud**. It exercises all nine sections in `setup()`:

```text
00.00.00.000 I fifo.ino:11 setup] === Fifo Basic Demo ===
00.00.00.000 I fifo.ino:12 setup] Buffer max size: 7
00.00.00.009 I fifo.ino:21 setup] Pushed 4 elements: {10, 20, 30, 40}
00.00.00.015 I fifo.ino:22 setup] count=4, free=3, empty=0, full=0
00.00.00.025 I fifo.ino:27 setup]   read_buf = {10, 20, 30, 40}
00.00.00.046 I fifo.ino:41 setup] count=7, full=1
00.00.00.050 I fifo.ino:46 setup] Push with overwrite=false when full: pushed 0 (expected 0)
00.00.00.080 I fifo.ino:69 setup]   front=20 (10 was evicted)
00.00.00.140 I fifo.ino:140 setup] ConsumeAll() visited 4 elements, sum=10, count=0
00.00.00.187 I fifo.ino:142 setup]
=== Demo Complete ===
```

The sketch uses `static cyf::Fifo<uint8_t, 8> g_fifo;` — a buffer of 8 slots holding at most 7 elements. `Push(data, count)` returns the number actually written (clamped to `free()`), and the `overwrite = true` overload evicts the oldest elements when full.

## How It Works

- **Power-of-two ring**: `Fifo<T, N>` requires `N >= 2` and `N` to be a power of two. Indices wrap with `& (N - 1)`, avoiding modulo.
- **One slot reserved**: `max_size() == N - 1`. The unused slot distinguishes `empty()` (`in_ == out_`) from `full()` (`count() == max_size()`).
- **Block operations**: `Push()` and `Pop()` copy at most two contiguous chunks via `memcpy`, writing or returning the number of elements actually transferred.
- **Overwrite mode**: `Push(data, count, true)` advances `out_` to make room, dropping the oldest elements. If `count > max_size()`, all old data is discarded and only the last `max_size()` elements are kept.
- **No synchronization**: this FIFO is for a single thread or for producer/consumer separated by a critical section. For cross-task/cross-core use, see `cyf::lockfree::spsc::Fifo`.

## API

All members are `inline` and `noexcept`.

### Core API

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| `Push` | `bool Push(const T& data) noexcept` | Appends one element; returns `false` when full |
| `Push` | `size_t Push(const T* data, size_t count) noexcept` | Appends up to `free()` elements; returns the count written |
| `Pop` | `bool Pop(T& data) noexcept` | Removes one element; returns `false` when empty |
| `Pop` | `size_t Pop(T* dest, size_t count) noexcept` | Removes up to `count()` elements; returns the count read |
| `ConsumeAll` | `template <typename F> size_t ConsumeAll(F&& f) noexcept` | Passes each pending `T&` to `f` in FIFO order, then drops them all; returns the number visited, with no per-item copy |
| `DiscardAll` | `void DiscardAll() noexcept` | Drops all pending elements without visiting them; alias of `Clear()` |

### Extras

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| `Clear` | `void Clear() noexcept` | Drops all pending elements |
| `Push` | `bool Push(const T& data, bool overwrite) noexcept` | Overwrite-mode single-element push |
| `Push` | `size_t Push(const T* data, size_t count, bool overwrite) noexcept` | Overwrite-mode block push; `overwrite == false` delegates to the core overload |
| `Peek` | `size_t Peek(T* dest, size_t count) const noexcept` | Copies up to `count()` elements without consuming them |
| `Peek` | `const T& Peek(size_t index = 0) const noexcept` / `T& Peek(size_t index = 0) noexcept` | Unchecked indexed read of the `index`-th pending element; precondition `index < count()` |
| `front` | `T& front() noexcept` (and `const` overload) | Unchecked access to the next element to pop; precondition `!empty()` |
| `operator[]` | `T& operator[](size_t index) noexcept` (and `const` overload) | Unchecked zero-copy indexed access; precondition `index < count()` |
| `Consume` | `void Consume(size_t count = 1) noexcept` | Advances the read pointer without copying (useful for DMA); precondition `count <= count()` |

### Queries

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| `empty` | `bool empty() const noexcept` | No pending elements |
| `full` | `bool full() const noexcept` | `count() == max_size()` |
| `count` | `size_t count() const noexcept` | Number of pending elements |
| `max_size` | `size_t max_size() const noexcept` | Usable capacity, `N - 1` for `Fifo<T, N>` |
| `free` | `size_t free() const noexcept` | Remaining capacity, `max_size() - count()` |

`FifoCore<T>` exposes the same members and takes an external buffer via `constexpr explicit FifoCore(T* buffer, size_t buffer_size) noexcept`.

## Configuration

| Parameter | Meaning | Constraint |
| --------- | ------- | ---------- |
| `T` | Element type | Trivially copyable on non-AVR (`static_assert`); copied with `memcpy` |
| `N` | Underlying buffer size in `Fifo<T, N>` | `>= 2` and a power of two, enforced by `static_assert` |

For `FifoCore<T>`, the caller must guarantee `buffer != nullptr`, `buffer_size >= 2`, and `buffer_size` is a power of two (no runtime checks).

## Platform Notes

- **No dynamic allocation**: `Fifo<T, N>` stores `T buffer_[N]` inside the object; `sizeof` is `N * sizeof(T) + 3 * sizeof(size_t)` plus padding.
- **AVR**: `<stddef.h>` and `<string.h>` are used; the `std::is_trivially_copyable` check is skipped because avr-libc has no `<type_traits>`.
- **ESP32 / ESP32-S3**: `<cstddef>`, `<cstring>`, and `<type_traits>` are used.
- **C++11**: `constexpr` constructor requires C++11 or later.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

- [`examples/fifo/fifo/fifo.ino`](../../../examples/fifo/fifo/fifo.ino) — nine-section walkthrough covering basic push/pop, full behavior, overwrite, `Peek`, `operator[]`, `Consume`, `FifoCore`, and `ConsumeAll`.

## See Also

- [Lock-free SPSC Fifo](../lockfree/spsc/fifo/fifo.md) — producer/consumer-safe variant
- [FixedBuffer](../fixed_buffer/fixed_buffer.md) — linear fixed-capacity buffer
