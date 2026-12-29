# 字节视图（`cyf/buffer_view.h`）

对一段字节区的非拥有只读视图，是 `cobs` 与 `robust_frame` 增量帧解码器的返回类型。

## 目录

- [快速上手](#快速上手)
- [语义](#语义)
- [API](#api)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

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

输出（串口监视器 115200）：

```text
length=3
11
```

## 语义

- **非拥有**：`BufferView` 只保存指针与长度，不分配、不拷贝、不释放所指字节。视图使用期间，调用方须保证底层存储有效。
- **只读**：`data()` 返回 `const uint8_t*`，不提供可写重载。
- **不做有效性检查**：构造时不会断言 `length > 0` 时 `data` 非空；解引用前请自行判断 `data() != nullptr`。
- **解码器返回约定**：无完整帧时 `Decode()` 返回 `{nullptr, 0}`；收齐一帧时返回指向解码器内部缓冲区的视图，该视图仅在下一次 `Decode()` 之前有效，需要跨调用保留时须自行拷贝。具体用法见 [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) 的 `CheckRoundTrip()`。
- **字面量类型**：`constexpr`，可在编译期构造与查询。

## API

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| 构造函数 | `constexpr BufferView(const uint8_t* data, size_t length) noexcept` | 包装已有字节区，不拷贝 |
| `data()` | `const uint8_t* data() const noexcept` | 字节区起始地址；空视图为 `nullptr` |
| `length()` | `size_t length() const noexcept` | 字节数 |
| `size()` | `size_t size() const noexcept` | `length()` 的别名 |

## 配置

无宏，也无模板参数。

## 平台说明

- **仅包含 `<stddef.h>` 与 `<stdint.h>`**。
- **C++11**：`constexpr` 需要 C++11 或更高；支持 `-fno-exceptions` 与 `-fno-rtti`。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

`BufferView` 由帧解码示例间接使用，而非单独演示：

- [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs/cobs.ino) —— `CheckRoundTrip()` 及重同步测试检查 `BufferView::data()`、`size()` 与 `length()`。
- [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) —— `loop()` 在每次 `Decode()` 后检查 `decoded_data.data()` 与 `decoded_data.length()`。

## 参见

- [COBS](../cobs/cobs.zh-CN.md) —— 返回 `BufferView` 的解码器
- [RobustFrame](../robust_frame/robust_frame.zh-CN.md) —— 返回 `BufferView` 的解码器
