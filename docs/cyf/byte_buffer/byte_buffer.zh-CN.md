# 堆字节缓冲区（`cyf/byte_buffer.h`）

堆分配、可移动的字节缓冲区，具有明确的所有权。存储位于堆上，由对象独占，对象析构时释放。

## 目录

- [快速上手](#快速上手)
- [所有权与错误处理](#所有权与错误处理)
- [API](#api)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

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

输出（串口监视器 115200）：

```text
16
3
```

## 所有权与错误处理

- **独占所有权**：`ByteBuffer` 拥有 `malloc` 分配的内存块，析构时释放。拷贝构造与拷贝赋值已删除；移动会转移所有权，并把源对象置为空（`buffer() == nullptr`、`size() == 0`）。
- **不检查分配结果**：构造函数与 `Resize()` 均不检查 `malloc`/`realloc` 是否成功。使用前应检查 `buffer() != nullptr`，在仅有 2 KB SRAM 的 AVR 上尤其必要。
- **`Resize()` 失败风险**：`Resize(size)` 直接把 `realloc` 结果赋给 `buffer_`，并总是把 `size_` 设为 `size`。若 `realloc` 失败返回 `nullptr`，原内存块将丢失（未被释放），且 `size()` 不再与 `buffer()` 对应。因此应把 `Resize()` 视为要求成功的操作；容量固定时优先使用 `FixedBuffer`。
- **无边界检查**：`operator[]` 不检查下标，调用方须保证 `pos < size()` 且 `buffer() != nullptr`。
- **不初始化内存**：分配出的字节不会被清零。

## API

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| 构造函数 | `explicit ByteBuffer(size_t size) noexcept` | 用 `malloc` 分配 `size` 字节；需检查 `buffer()` |
| 析构函数 | `~ByteBuffer() noexcept` | 非空时释放内存块 |
| 移动构造 | `ByteBuffer(ByteBuffer&& other) noexcept` | 转移所有权，`other` 变为空 |
| 移动赋值 | `ByteBuffer& operator=(ByteBuffer&& other) noexcept` | 释放当前块后转移所有权；自赋值安全 |
| `Resize()` | `void Resize(size_t size)` | 调用 `realloc` 并更新 `size()`；要求成功 |
| `buffer()` | `uint8_t* buffer() noexcept`（含 `const` 重载） | 原始指针；分配失败或移动后为 `nullptr` |
| `data()` | `uint8_t* data() noexcept`（含 `const` 重载） | `buffer()` 的别名 |
| `size()` | `size_t size() const noexcept` | 请求的字节数 |
| `operator[]` | `uint8_t& operator[](size_t pos) noexcept`（含 `const` 重载） | 无检查访问；前置条件 `pos < size()` |

拷贝构造与拷贝赋值已删除。

## 配置

无宏，也无模板参数；大小由构造函数与 `Resize()` 的运行期参数决定。

## 平台说明

- **动态分配**：依赖 `<stdlib.h>` 的 `malloc`/`realloc`/`free`。AVR 上堆与栈共享 SRAM，碎片化与分配失败均可能发生。编译期已知最大容量时，优先使用 `FixedBuffer` 或 `Array`。
- **C++11**：移动语义需要 C++11 或更高。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

`ByteBuffer` 没有独立 sketch，供应用程序按需使用。随库示例采用的无动态分配固定容量方案见 [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) 与 [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino)。

## 参见

- [FixedBuffer](../fixed_buffer/fixed_buffer.zh-CN.md) —— 容量固定的无分配缓冲区
- [Array](../array/array.zh-CN.md) —— 元素内嵌的固定长度数组
- [BufferView](../buffer_view/buffer_view.zh-CN.md) —— 对外部字节的非拥有视图
