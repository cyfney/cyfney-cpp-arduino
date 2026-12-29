# 单线程环形缓冲区（`cyf/fifo.h`）

元素内嵌的单线程环形缓冲区，支持可选的覆盖写模式。核心接口与 `cyf::lockfree::spsc::Fifo` 对齐，额外提供覆盖写、`Peek`、`Consume`、随机访问与 `Clear`。

## 目录

- [快速上手](#快速上手)
- [工作原理](#工作原理)
- [API](#api)
  - [核心接口](#核心接口)
  - [扩展接口](#扩展接口)
  - [状态查询](#状态查询)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

编译并烧录完整演示 [`examples/fifo/fifo/fifo.ino`](../../../examples/fifo/fifo/fifo.ino) 到 Arduino UNO，打开串口监视器，波特率设为 **115200**。该 sketch 在 `setup()` 中依次演示九个部分：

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

示例使用 `static cyf::Fifo<uint8_t, 8> g_fifo;`：底层 8 个槽位，最多存放 7 个元素。`Push(data, count)` 返回实际写入数量（不超过 `free()`）；`overwrite = true` 的重载在满时淘汰最旧元素。

## 工作原理

- **2 的幂环形索引**：`Fifo<T, N>` 要求 `N >= 2` 且为 2 的幂，索引通过 `& (N - 1)` 回绕，避免除法取模。
- **预留一个槽位**：`max_size() == N - 1`，空槽用于区分 `empty()`（`in_ == out_`）与 `full()`（`count() == max_size()`）。
- **块操作**：`Push()` 与 `Pop()` 以至多两段连续内存经 `memcpy` 拷贝，返回实际写入或读出的元素数。
- **覆盖写模式**：`Push(data, count, true)` 前移 `out_` 腾出空间，丢弃最旧元素；若 `count > max_size()`，则丢弃全部旧数据，仅保留最后 `max_size_` 个元素。
- **无同步机制**：本缓冲区面向单线程，或由调用方在临界区内协调生产者与消费者。跨任务/跨核场景请使用 `cyf::lockfree::spsc::Fifo`。

## API

所有成员均为 `inline` 且 `noexcept`。

### 核心接口

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| `Push` | `bool Push(const T& data) noexcept` | 追加一个元素；满时返回 `false` |
| `Push` | `size_t Push(const T* data, size_t count) noexcept` | 追加至多 `free()` 个元素，返回实际写入数 |
| `Pop` | `bool Pop(T& data) noexcept` | 弹出一个元素；空时返回 `false` |
| `Pop` | `size_t Pop(T* dest, size_t count) noexcept` | 弹出至多 `count()` 个元素，返回实际读出数 |
| `ConsumeAll` | `template <typename F> size_t ConsumeAll(F&& f) noexcept` | 按 FIFO 顺序把每个待处理 `T&` 传给 `f`，随后全部丢弃；返回访问数量，无逐元素拷贝 |
| `DiscardAll` | `void DiscardAll() noexcept` | 不访问元素直接丢弃全部待处理数据；`Clear()` 的别名 |

### 扩展接口

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| `Clear` | `void Clear() noexcept` | 丢弃全部待处理元素 |
| `Push` | `bool Push(const T& data, bool overwrite) noexcept` | 覆盖写模式的单元素写入 |
| `Push` | `size_t Push(const T* data, size_t count, bool overwrite) noexcept` | 覆盖写模式的块写入；`overwrite == false` 转调核心重载 |
| `Peek` | `size_t Peek(T* dest, size_t count) const noexcept` | 拷贝至多 `count()` 个元素而不消费 |
| `Peek` | `const T& Peek(size_t index = 0) const noexcept` / `T& Peek(size_t index = 0) noexcept` | 无检查读取第 `index` 个待处理元素；前置条件 `index < count()` |
| `front` | `T& front() noexcept`（含 `const` 重载） | 无检查访问下一个待弹出元素；前置条件 `!empty()` |
| `operator[]` | `T& operator[](size_t index) noexcept`（含 `const` 重载） | 无检查零拷贝随机访问；前置条件 `index < count()` |
| `Consume` | `void Consume(size_t count = 1) noexcept` | 前移读指针而不拷贝（适用于 DMA）；前置条件 `count <= count()` |

### 状态查询

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| `empty` | `bool empty() const noexcept` | 无待处理元素 |
| `full` | `bool full() const noexcept` | `count() == max_size()` |
| `count` | `size_t count() const noexcept` | 待处理元素数 |
| `max_size` | `size_t max_size() const noexcept` | 可用容量，`Fifo<T, N>` 下为 `N - 1` |
| `free` | `size_t free() const noexcept` | 剩余空间，`max_size() - count()` |

`FifoCore<T>` 提供相同成员，并通过 `constexpr explicit FifoCore(T* buffer, size_t buffer_size) noexcept` 接收外部缓冲区。

## 配置

| 参数 | 含义 | 约束 |
| ---- | ---- | ---- |
| `T` | 元素类型 | 非 AVR 上须可平凡拷贝（`static_assert`）；以 `memcpy` 拷贝 |
| `N` | `Fifo<T, N>` 的底层缓冲区大小 | `>= 2` 且为 2 的幂，由 `static_assert` 强制 |

使用 `FifoCore<T>` 时，调用方须保证 `buffer != nullptr`、`buffer_size >= 2` 且为 2 的幂（无运行时检查）。

## 平台说明

- **无动态分配**：`Fifo<T, N>` 的 `T buffer_[N]` 内嵌于对象，`sizeof` 为 `N * sizeof(T) + 3 * sizeof(size_t)` 加对齐填充。
- **AVR**：使用 `<stddef.h>` 与 `<string.h>`；因 avr-libc 无 `<type_traits>`，跳过 `std::is_trivially_copyable` 断言。
- **ESP32 / ESP32-S3**：使用 `<cstddef>`、`<cstring>` 与 `<type_traits>`。
- **C++11**：`constexpr` 构造函数需要 C++11 或更高。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

- [`examples/fifo/fifo/fifo.ino`](../../../examples/fifo/fifo/fifo.ino) —— 九段式演示，覆盖基本读写、满状态、覆盖写、`Peek`、`operator[]`、`Consume`、`FifoCore` 与 `ConsumeAll`。

## 参见

- [无锁 SPSC FIFO](../lockfree/spsc/fifo/fifo.zh-CN.md) —— 支持生产者/消费者并发的版本
- [FixedBuffer](../fixed_buffer/fixed_buffer.zh-CN.md) —— 线性定长容量缓冲区
