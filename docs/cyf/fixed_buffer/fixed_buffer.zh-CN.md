# 定长容量缓冲区（`cyf/fixed_buffer.h`）

存储内嵌于对象（栈上或静态存储期）的定长容量缓冲区，有效长度在运行期变化且不超过 `Capacity`。不涉及动态分配。

## 目录

- [快速上手](#快速上手)
- [内存模型](#内存模型)
- [API](#api)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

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

输出（串口监视器 115200）：

```text
size=3
first=0x11
```

## 内存模型

- **内嵌存储**：`T data_[Capacity]` 是对象成员，因此 `sizeof(FixedBuffer<T, Capacity>) == Capacity * sizeof(T) + sizeof(size_t)`（另含对齐填充）。拷贝对象会同时拷贝元素与当前长度。
- **两个构造函数**：`FixedBuffer()` 不初始化原始存储，仅设 `size_ = 0`；`FixedBuffer(ZeroInitTag)` 零初始化存储且为 `constexpr`，供需要编译期常量对象的解码器使用。只读取 `[0, size())` 范围内的元素。
- **长度与容量**：`capacity()` 是编译期常量；`size()` 是当前有效元素数，恒满足 `size() <= capacity()`。`Resize()` 只改变 `size()`，不初始化新元素。
- **无检查访问**：`operator[]` 与 `at()` 均不做边界检查，调用方须保证 `pos < size()`。

## API

所有成员均为 `inline` 且 `noexcept`；`capacity()` 为 `static constexpr`。

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| `ZeroInitTag` | `struct ZeroInitTag {}` | 选择 `constexpr` 零初始化构造函数的标签 |
| 构造函数 | `FixedBuffer() noexcept`；`constexpr FixedBuffer(ZeroInitTag) noexcept` | 空缓冲区；带标签的版本同时清零存储 |
| `capacity()` | `static constexpr size_t capacity() noexcept` | 编译期容量 |
| `data()` | `T* data() noexcept`（含 `const` 重载） | 原始存储指针 |
| `size()` | `size_t size() const noexcept` | 当前有效元素数 |
| `empty()` / `full()` | `bool empty() const noexcept` / `bool full() const noexcept` | `size() == 0` / `size() == Capacity` |
| `begin()` / `end()` | `iterator` / `const_iterator` | 覆盖 `[0, size())` 的指针区间，可用于 range-based `for` |
| `operator[]` / `at()` | `T&`（含 `const` 重载） | 无检查访问；前置条件 `pos < size()` |
| `Resize()` | `bool Resize(size_t size) noexcept` | `size <= Capacity` 时设置长度；否则返回 `false` 且不改变状态 |
| `PushBack()` | `bool PushBack(const T& value) noexcept` | 追加一个元素；已满时返回 `false` |
| `Append()` | `bool Append(const T* data, size_t count) noexcept` | 原子追加 `count` 个元素；`data == nullptr` 或 `count > Capacity - size()` 时返回 `false`，失败时不写入任何元素 |
| `Clear()` | `void Clear() noexcept` | 将 `size()` 置 `0`，不擦除底层字节 |

类型别名：`value_type`、`iterator`（`T*`）、`const_iterator`（`const T*`）。

## 配置

| 参数 | 含义 | 约束 |
| ---- | ---- | ---- |
| `T` | 元素类型 | 使用 `PushBack`/`Append` 时需可拷贝赋值 |
| `Capacity` | 最大元素数 | 必须 `> 0`，由 `static_assert` 强制 |

## 平台说明

- **无动态分配**：存储随对象分配。AVR 上较大的 `FixedBuffer` 会在定义处占用 RAM，需结合栈与 SRAM 余量确定容量。
- **C++11**：需要 `constexpr`、`static_assert`、`noexcept`。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

`FixedBuffer` 由分帧编解码器使用，并通过其示例间接验证：

- [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) —— `Encode<MaxPayloadSize>()` 返回栈上 `FixedBuffer` 保存编码帧；`Decoder` 内部也用其保存载荷。
- [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) —— `Encode<kMaxPayloadSize>()` 返回 `FixedBuffer`，逐字节遍历发送。

## 参见

- [Array](../array/array.zh-CN.md) —— 元素内嵌、带公开 `data` 成员且无长度字段的固定长度数组
- [ByteBuffer](../byte_buffer/byte_buffer.zh-CN.md) —— 堆分配、容量运行期可变的缓冲区
- [BufferView](../buffer_view/buffer_view.zh-CN.md) —— 对外部字节的非拥有视图
