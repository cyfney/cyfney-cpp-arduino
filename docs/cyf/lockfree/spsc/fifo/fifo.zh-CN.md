# 无锁 SPSC FIFO（`cyf/lockfree/spsc/fifo.h`）

使用 acquire/release 原子索引的无锁单生产者/单消费者环形缓冲区，适用于在两个任务或两个核之间传递数据，无需关中断或互斥锁。

## 目录

- [快速上手](#快速上手)
- [并发模型](#并发模型)
- [API](#api)
  - [生产者侧](#生产者侧)
  - [消费者侧](#消费者侧)
  - [查询](#查询)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

编译并烧录单任务接口演示 [`examples/lockfree/spsc/fifo/fifo/fifo.ino`](../../../../../examples/lockfree/spsc/fifo/fifo/fifo.ino) 到 Arduino UNO，打开串口监视器，波特率设为 **115200**：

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

真正的双核并发压力测试见 [`examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino`](../../../../../examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino)：在 ESP32 或 ESP32-S3 上把生产者固定在 core 0、消费者固定在 core 1，交换单调递增序列，并校验读出序列是写入序列的前缀。

## 并发模型

- **单生产者、单消费者**：`in_` 仅由生产者写，`out_` 仅由消费者写。生产者通过 release store 发布 `in_`，消费者通过 acquire load 观察；`out_` 方向同理。
- **Push 不阻塞、不覆盖**：满时 `Push()` 返回 `false`（单元素）或实际写入数（块形式），由调用方决定等待或重试策略。
- **消费者侧操作**：`Pop`、`DiscardAll`、`DiscardOne`、`ConsumeAll`、`front`、`size`、`operator[]` 直接读写 `out_`，须仅由消费者调用。由于这些方法只会把 `out_` 推进到 acquire 读入的 `in_`，因此与并发生产者的 `Push` 是安全的。
- **`back()`**：返回最近发布的元素（最新样本），不触碰 `out_`，观察者也可读取；但槽位归生产者所有，环形回绕后可能被覆盖，因此应拷贝值而非长期持有引用。仅在 `!empty()` 时有效。
- **不支持多生产者或多消费者**：两个生产者或两个消费者并发调用会产生数据竞争。

## API

所有成员均为 `inline` 且 `noexcept`。

### 生产者侧

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| `Push` | `bool Push(const T& data) noexcept` | 追加一个元素；满时返回 `false` |
| `Push` | `size_t Push(const T* data, size_t count) noexcept` | 追加至多 `free()` 个元素，返回实际写入数 |

### 消费者侧

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| `Pop` | `bool Pop(T& data) noexcept` | 弹出一个元素；空时返回 `false` |
| `Pop` | `size_t Pop(T* dest, size_t count) noexcept` | 弹出至多 `size()` 个元素，返回实际读出数 |
| `DiscardAll` | `void DiscardAll() noexcept` | 丢弃全部待处理元素；与并发生产者 `Push` 安全 |
| `DiscardOne` | `void DiscardOne() noexcept` | 仅丢弃一个元素；前置条件 `!empty()` |
| `ConsumeAll` | `template <typename F> size_t ConsumeAll(F&& f) noexcept` | 按 FIFO 顺序把每个待处理 `T&` 传给 `f` 后全部丢弃；事先快照元素数，并发生产者填充不受影响 |
| `front` | `T& front() noexcept`（含 `const` 重载） | 无检查访问下一个待弹出元素；前置条件 `!empty()` |
| `size` | `FifoIndex size() const noexcept` | 待处理元素数（仅限消费者侧） |
| `operator[]` | `const T& operator[](FifoIndex i) const noexcept` | 无检查、不消费的按下标读取；前置条件 `i < size()` |

### 查询

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| `empty` | `bool empty() const noexcept` | `ReadOnce(in_) == out_` |
| `back` | `const T& back() const noexcept` | 最近发布的元素；仅在 `!empty()` 时有效 |

`FifoCore<T>` 提供相同接口，并通过 `constexpr explicit FifoCore(T* buffer, FifoIndex buffer_size) noexcept` 接收外部缓冲区。

## 配置

| 参数 | 含义 | 约束 |
| ---- | ---- | ---- |
| `T` | 元素类型 | 非 AVR 上须可平凡拷贝（`static_assert`）；以 `memcpy` 拷贝 |
| `N` | `Fifo<T, N>` 的底层缓冲区大小 | `>= 2`、2 的幂，且 `<= FifoIndex(-1) / 2 + 1`（AVR 最大 128，32 位最大 `2^31`，64 位最大 `2^63`） |

使用 `FifoCore<T>` 时，调用方须保证 `buffer != nullptr`、`buffer_size >= 2` 且为 2 的幂。

## 平台说明

- **AVR**：`FifoIndex` 为 `uint8_t`（该平台唯一的原子宽度；avr-gcc 7.3 无法链接 4 字节 `__atomic` 操作）。因无 `<atomic>`，直接用 `__atomic_load_n` / `__atomic_store_n` 内建函数实现 acquire/release。最大 `N` 为 128（可用容量 127）。
- **ESP32 / ESP32-S3**：`FifoIndex` 为 `size_t`，用 `std::atomic<FifoIndex>` 重解释普通索引成员（仅 acquire load / release store）。不使用 RMW 操作，即使在 `-mdisable-hardware-atomics` 下也保持内联。
- **无动态分配**：`Fifo<T, N>` 的 `T buffer_[N]` 内嵌于对象。
- **C++11**：`constexpr` 构造函数需要 C++11 或更高。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

- [`examples/lockfree/spsc/fifo/fifo/fifo.ino`](../../../../../examples/lockfree/spsc/fifo/fifo/fifo.ino) —— 单任务接口演示（全部板型）。
- [`examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino`](../../../../../examples/lockfree/spsc/fifo/fifo_sync/fifo_sync.ino) —— ESP32 / ESP32-S3 双核压力测试，使用 FreeRTOS 任务、互斥锁保护的参照链表与随机延迟。AVR 上无法编译（依赖 `<atomic>`、`<mutex>` 与 FreeRTOS）。

## 参见

- [Fifo](../../../fifo/fifo.zh-CN.md) —— 单线程环形缓冲区，支持覆盖写与 `Peek`
