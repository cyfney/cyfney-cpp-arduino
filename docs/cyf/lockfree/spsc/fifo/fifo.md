# Lock-free SPSC Fifo (`cyf/lockfree/spsc/fifo.h`)

A lock-free, single-producer/single-consumer ring buffer using acquire/release atomic indices. Designed for passing data between two tasks or two cores without disabling interrupts or taking a mutex.

## Table of Contents

- [Quick Start](#quick-start)
- [Concurrency Model](#concurrency-model)
- [API](#api)
  - [Producer Side](#producer-side)
  - [Consumer Side](#consumer-side)
  - [Queries](#queries)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

Compile and upload the single-task API demo [`examples/lockfree/spsc/fifo/fifo/fifo.ino`](../../../../../examples/lockfree/spsc/fifo/fifo/fifo.ino) to Arduino UNO, then open the Serial Monitor at **115200 baud**:

```text
00.00.00.000 I fifo.ino:22 setup] === SPSC FIFO Basic Demo ===
00.00.00.000 I fifo.ino:23 setup] Lock-free single-producer/single-consumer ring buffer.
00.00.00.007 I fifo.ino:24 setup] Capacity: 7 elements (Fifo<uint8_t, 8>, one slot reserved).
00.00.00.029 I fifo.ino:32 setup] empty() at start: 1
00.00.00.034 I fifo.ino:34 setup] Push(10) -> 1
00.00.00.053 I fifo.ino:41 setup] Pop(v) -> 1, v=10
00.00.00.057 I fifo.ino:43 setup] Pop(v) -> 1, v=20
00.00.00.072 I fifo.ino:53 setup] Push(tx, 5) -> pushed 5
00.00.00.077 I fifo.ino:58 setup] Pop(rx, 8) -> popped 5: {1, 2, 3, 4, 5}
00.00.00.096 I fifo.ino:71 setup] Push(99) when full -> 0 (false: rejected, no overwrite)
00.00.00.120 I fifo.ino:83 setup] DiscardAll() -> empty()=1
00.00.00.130 I fifo.ino:95 setup] ConsumeAll() visited 3 elements, sum=6, empty()=1
00.00.00.137 I fifo.ino:97 setup]
=== Demo Complete ===
```

For a real two-core concurrency stress test, upload [`examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino`](../../../../../examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino) to ESP32 or ESP32-S3: a producer pinned to core 0 and a consumer pinned to core 1 exchange a monotonic sequence and verify that the read stream is a prefix of the written stream.

## Concurrency Model

- **One producer, one consumer**: `in_` is written only by the producer; `out_` is written only by the consumer. The producer publishes data with a release store on `in_`; the consumer observes it with an acquire load. The same discipline applies in reverse for `out_`.
- **Push never blocks and never overwrites**: when full, `Push()` returns `false` (single element) or the number actually written (block form). The caller decides how to wait or retry.
- **Consumer-side operations**: `Pop`, `DiscardAll`, `DiscardOne`, `ConsumeAll`, `front`, `size`, and `operator[]` access `out_` plainly and must be called from the consumer only. `DiscardAll`, `DiscardOne`, and `ConsumeAll` are safe against a concurrent producer because they only advance `out_` up to an acquire-loaded `in_`.
- **`back()`**: returns the most recently published element (freshest sample). It does not touch `out_`, so an observer may read it too, but the producer owns the slot and can overwrite it once the buffer wraps — copy the value instead of holding the reference. Valid when `!empty()`.
- **No multi-producer or multi-consumer support**: concurrent calls from two producers or two consumers are data races.

## API

All members are `inline` and `noexcept`.

### Producer Side

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| `Push` | `bool Push(const T& data) noexcept` | Appends one element; returns `false` when full |
| `Push` | `size_t Push(const T* data, size_t count) noexcept` | Appends up to `free()` elements; returns the count written |

### Consumer Side

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| `Pop` | `bool Pop(T& data) noexcept` | Removes one element; returns `false` when empty |
| `Pop` | `size_t Pop(T* dest, size_t count) noexcept` | Removes up to `size()` elements; returns the count read |
| `DiscardAll` | `void DiscardAll() noexcept` | Drops all pending elements; safe against concurrent producer `Push` |
| `DiscardOne` | `void DiscardOne() noexcept` | Drops exactly one element; precondition `!empty()` |
| `ConsumeAll` | `template <typename F> size_t ConsumeAll(F&& f) noexcept` | Passes each pending `T&` to `f` in FIFO order, then drops them; the element count is snapshotted up front so a concurrent producer is unaffected |
| `front` | `T& front() noexcept` (and `const` overload) | Unchecked access to the next element to pop; precondition `!empty()` |
| `size` | `FifoIndex size() const noexcept` | Number of pending elements (consumer-side only) |
| `operator[]` | `const T& operator[](FifoIndex i) const noexcept` | Unchecked indexed read without consuming; precondition `i < size()` |

### Queries

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| `empty` | `bool empty() const noexcept` | `ReadOnce(in_) == out_` |
| `back` | `const T& back() const noexcept` | Most recently published element; valid when `!empty()` |

`FifoCore<T>` exposes the same API and takes an external buffer via `constexpr explicit FifoCore(T* buffer, FifoIndex buffer_size) noexcept`.

## Configuration

| Parameter | Meaning | Constraint |
| --------- | ------- | ---------- |
| `T` | Element type | Trivially copyable on non-AVR (`static_assert`); copied with `memcpy` |
| `N` | Underlying buffer size in `Fifo<T, N>` | `>= 2`, power of two, and `<= FifoIndex(-1) / 2 + 1` (max 128 on AVR, `2^31` on 32-bit, `2^63` on 64-bit) |

For `FifoCore<T>`, the caller must guarantee `buffer != nullptr`, `buffer_size >= 2`, and `buffer_size` is a power of two.

## Platform Notes

- **AVR**: `FifoIndex` is `uint8_t` (the only atomic width available there; avr-gcc 7.3 cannot link 4-byte `__atomic` ops). Acquire/release uses `__atomic_load_n` / `__atomic_store_n` builtins directly because `<atomic>` is unavailable. Maximum `N` is 128 (usable capacity 127).
- **ESP32 / ESP32-S3**: `FifoIndex` is `size_t`, using `std::atomic<FifoIndex>` reinterpreted over the plain index member (acquire load / release store only). No RMW operations are used, so it stays inline even under `-mdisable-hardware-atomics`.
- **No dynamic allocation**: `Fifo<T, N>` stores `T buffer_[N]` inside the object.
- **C++11**: `constexpr` constructor requires C++11 or later.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

- [`examples/lockfree/spsc/fifo/fifo/fifo.ino`](../../../../../examples/lockfree/spsc/fifo/fifo/fifo.ino) — single-task API walkthrough (all boards).
- [`examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino`](../../../../../examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino) — dual-core ESP32/ESP32-S3 stress test using FreeRTOS tasks, mutex-protected reference lists, and randomized delays. Does not compile on AVR (requires `<atomic>`, `<mutex>`, and FreeRTOS).

## See Also

- [Fifo](../../../fifo/fifo.md) — single-threaded ring buffer with overwrite mode and `Peek`
