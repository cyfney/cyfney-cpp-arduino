# COBS（`cyf/cobs.h`）

一致开销字节填充（Consistent Overhead Byte Stuffing，COBS）编码，配合 `0x00` 帧分隔符：把任意二进制载荷转换为内部不含 `0x00` 的字节流，从而可用单个分隔符定界，额外开销上界为每 254 字节载荷至多 1 字节。

## 目录

- [快速开始](#快速开始)
- [工作原理](#工作原理)
  - [编码字节](#编码字节)
  - [分帧](#分帧)
  - [最坏情况大小](#最坏情况大小)
- [接口](#接口)
  - [`MaxEncodedLength`](#maxencodedlength)
  - [`Encode`](#encode)
  - [`ErrorCode`](#errorcode)
  - [`Decoder`](#decoder)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速开始

```cpp
#include "cyf.h"  // Always include the root header first (Arduino library discovery)
#include "cyf/cobs.h"

void setup() {
  Serial.begin(115200);

  const uint8_t payload[3] = {0x01, 0x00, 0x02};
  uint8_t frame[cyf::cobs::MaxEncodedLength(sizeof(payload))];

  const size_t n = cyf::cobs::Encode(payload, sizeof(payload), frame, sizeof(frame));

  cyf::cobs::Decoder<8> decoder;
  cyf::BufferView decoded(nullptr, 0);
  for (size_t i = 0; i < n; ++i) {
    const cyf::BufferView result = decoder.Decode(frame[i]);
    if (result.data() != nullptr) {
      decoded = result;
    }
  }

  Serial.print("frame length: ");
  Serial.println(n);
  Serial.print("decoded length: ");
  Serial.println(decoded.size());
}

void loop() {}
```

输出（串口监视器波特率 115200）：

```text
frame length: 5
decoded length: 3
```

编码后的帧为 `02 01 02 02 00`：开头的 `02` 表示"距下一个零还有两个字节"，末尾的 `00` 是帧分隔符。

## 工作原理

### 编码字节

COBS 把载荷划分为若干组，每组前面是一个一字节的 **code**，取值等于到其后零字节为止的字节数（含该零）：

- code `0x01` 表示空组（源字节为 `0x00`）。
- code `0x02` 表示一个数据字节后跟一个零。
- code `0xFF` 表示连续 254 个非零字节，其后**没有**隐含的零。这是组与组之间不插入零的唯一情况。

载荷中的零字节从不写入输出，而是由结束前一组的 code 字节表示。当最后一组的数据在载荷末尾结束时，会补写一个终止 code 字节，因此空载荷编码为单个 `0x01`。

### 分帧

本模块在编码块之后追加一个 `0x00` 字节。由于编码块内部永不出现 `0x00`，分隔符的含义是唯一的：它只能是帧边界，连续的分隔符表示线路空闲。`Decoder` 每次喂入一个字节，收齐完整帧时返回指向其内部缓冲区的 `BufferView`。该视图在下一帧完成之前保持有效。

### 最坏情况大小

对 `n` 字节载荷，COBS 最多增加 `ceil(n / 254)` 个 code 字节。为避免运行时除法，`MaxEncodedLength(n)` 采用位移上界 `n + (n >> 7) + 2`（用除以 128 代替除以 254）。由于 254 不是 2 的幂，该上界偏保守：`n >> 7` 恒不小于 `n / 254`，最多多预留约 0.4% 空间。按该长度分配缓冲区后，`Encode` 绝不会溢出输出缓冲区。

| 载荷字节数 | 最大帧字节数 |
| ---------- | ------------ |
| 0 | 2 |
| 1 | 3 |
| 253 | 256 |
| 254 | 257 |
| 255 | 258 |
| 508 | 513 |

## 接口

所有函数均为 `inline`，适用处带 `noexcept`，不抛异常也不分配内存。

### `MaxEncodedLength`

```cpp
constexpr inline size_t MaxEncodedLength(size_t data_length) noexcept;
```

返回 `data_length` 字节载荷的编码帧长度上界（含分隔符）。实现为 `data_length + (data_length >> 7) + 2`：无除法的保守上界（`>> 7` 即除以 128，恒不小于 `n / 254`）。该函数为 `constexpr`，可用于声明栈上数组或出现在 `static_assert` 中。

### `Encode`

提供三个重载，产生的字节完全相同。

```cpp
// 通过回调逐块输出（平台无关），含分隔符。
using WriteCallback = void (*)(const uint8_t* bytes, size_t length, void* context);
inline void Encode(const uint8_t* data, size_t length, WriteCallback write,
                   void* context) noexcept;

// 写入调用者提供的缓冲区。返回写入字节数；输入非法或容量不足时返回 0。
// 要求 out_capacity >= MaxEncodedLength(length)。
inline size_t Encode(const uint8_t* data, size_t length, uint8_t* out_buffer,
                     size_t out_capacity) noexcept;

// 栈上分配的 FixedBuffer；size() 即帧长度。
template <size_t MaxPayloadSize>
inline FixedBuffer<uint8_t, MaxEncodedLength(MaxPayloadSize)> Encode(
    const uint8_t* data, size_t length) noexcept;
```

- 仅当 `length == 0` 时 `data` 可为 `nullptr`（空载荷合法，编码为 `01 00`）。
- 回调重载逐组写出，栈缓冲区在运行时按 `min(length, 254) + 1` 字节分配（用比较实现，无除法），无需整帧缓冲，短载荷占用更少栈空间。这是变长数组（VLA），属 GCC/Clang 扩展，avr-g++ 支持，但不是标准 C++。每帧可能多次调用 `write`，最后一次调用携带末尾分隔符；`context` 原样透传。当 `write == nullptr` 或 `data == nullptr && length > 0` 时不输出任何字节。
- 容量不足时缓冲区重载返回 `0` 而不会溢出；消费 `out_buffer` 前应检查返回值。
- 当 `length > MaxPayloadSize` 时模板重载返回空缓冲区。`MaxPayloadSize` 必须大于零（`static_assert`）。

### `ErrorCode`

```cpp
enum class ErrorCode : uint8_t {
  kNone = 0,
  kBufferOverflow,  // 载荷超过 MaxPayloadSize
  kTruncatedFrame,  // 一组成员数据未收齐就遇到分隔符
};
```

### `Decoder`

```cpp
template <size_t MaxPayloadSize>
class Decoder {
 public:
  constexpr Decoder() noexcept = default;
  constexpr ErrorCode error() const noexcept;
  void reset_error() noexcept;
  BufferView Decode(uint8_t byte) noexcept;
};
```

`Decode` 每次消费一个字节；仅当该字节使一帧收齐时返回 `data()` 非空的 `BufferView`，否则返回 `{nullptr, 0}`。返回的视图指向解码器内部的 `FixedBuffer<uint8_t, MaxPayloadSize>`，**仅在下一次 `Decode()` 调用之前有效**；若需跨调用保留载荷，请自行拷贝。

`Decoder` 是字面量类型：默认构造函数与 `error()` 均为 `constexpr`，可在编译期构造并查询：

```cpp
constexpr cyf::cobs::Decoder<8> decoder{};
static_assert(decoder.error() == cyf::cobs::ErrorCode::kNone, "");
```

为此 `decoded_` 采用零初始化，因此构造解码器时其载荷缓冲区总是被清空。

重新同步规则：

- 帧外的 `0x00` 视为空闲，不产生输出。
- 仅当一帧的最后一组完整收齐时才接受该帧；被截断的帧（一组成员数据尚未收齐就遇到分隔符）会被丢弃，并置 `kTruncatedFrame`。
- 载荷超过 `MaxPayloadSize` 会使内部缓冲区溢出，丢弃当前帧、从下一个字节重新开始，并置 `kBufferOverflow`。
- 分隔符的判断先于 code 字节状态，因此即使 code 字节被破坏也无法吞掉分隔符。以下损坏都会在下一个分隔符处被丢弃，且不影响紧随其后的正常帧：组被截断、载荷数据中混入分隔符、code 字节被改大（如 `0xFF` 声明 254 字节）、code 字节被改小、帧前垃圾字节、连续多个损坏帧。
- COBS 只负责分帧，不负责完整性校验。若损坏后的载荷仍构成结构上合法的帧，它会被原样交付；只有结构性损坏才会被检出。如需校验内容，请在载荷内附加校验和。

`error()` 是属性式访问器，返回当前错误码。错误会一直保留，直到调用 `reset_error()` 或下一帧成功完成；空闲分隔符既不产生错误也不清除错误。当 `Decode` 返回 `{nullptr, 0}` 时查询它，即可区分"帧尚未收齐"与"帧已被丢弃"。新建的 `Decoder` 初始错误码为 `kNone`。

`reset_error()` 清除错误码。被丢弃的帧已由 `Decode` 在内部放弃，因此清除错误即可继续接收。

`Decoder` 不可拷贝。`MaxPayloadSize` 必须大于零（`static_assert`）。

## 配置

没有宏或编译开关，配置完全通过 `Encode<MaxPayloadSize>` 与 `Decoder<MaxPayloadSize>` 的模板参数完成：

| 参数 | 含义 | 约束 |
| ---- | ---- | ---- |
| `MaxPayloadSize` | 可接受的最大载荷字节数 | 必须 `> 0` |

`MaxPayloadSize` 应取实际发送的最大载荷长度；它决定解码器的 RAM 占用（`MaxPayloadSize` 字节）和 `Encode` 模板重载的栈缓冲区大小（`MaxEncodedLength(MaxPayloadSize)` 字节）。

## 平台说明

- **无动态分配**：`Encode` 使用调用者的缓冲区、运行时确定大小的栈分组缓冲区（回调重载，至多 255 字节）或栈上 `FixedBuffer`；`Decoder` 的载荷缓冲区位于对象内部。
- **VLA 扩展**：回调重载用 `length` 声明变长数组，可在 GCC/Clang/avr-g++ 下编译，但不是 ISO C++；不支持 VLA 的编译器请改用缓冲区重载或 `FixedBuffer` 重载。
- **平台无关**：头文件不再引用 `Stream` 或任何 Arduino 专有类型，所有重载在 AVR、ESP32 与宿主机上行为一致。如需对接 `Stream`，可写一个回调把 `write(bytes, length)` 转发给 `stream.write(bytes, length)`。
- **AVR**：255 字节栈缓冲区加上默认的 256 字节日志格式化缓冲区，需与局部变量一同放入栈中；在 2 KB SRAM 的设备上应适度控制 `MaxPayloadSize`。自测 sketch 使用 `260`，编译后全局变量约 1.1 KB。
- **C++11**：需要 `constexpr`、`static_assert`、类内成员初始化和 `noexcept`；在 `-Wall -Wextra` 下无警告。
- **包含顺序**：先包含 `"cyf.h"`，再包含 `"cyf/cobs.h"`，以保证 Arduino 库发现机制链接本库。
- **不提供检错**：COBS 只负责分帧，不负责完整性校验。若需检测数据损坏，可在编码前对载荷附加 CRC（例如 `cyf/crc8.h`）。

## 示例

自测 sketch [`examples/cobs/cobs/cobs.ino`](../../../examples/cobs/cobs.ino) 覆盖三个 `Encode` 重载，以及边界长度（0、1、253、254、255、256）、五种载荷模式、截断帧、连续帧和错误码检查（`kTruncatedFrame`、`kBufferOverflow`、经 `reset_error()` 与成功帧清除）。它还注入六种损坏（组被截断、混入分隔符、code 字节被改大/改小、帧前垃圾字节、连续损坏），并验证紧随其后的正常帧仍能正确解出。其回调通过 `context` 把字节写入缓冲区，测试本身不依赖 `Stream`；每两秒向串口打印 `PASS` 或 `FAIL`。

## 参见

- [模块文档规范](../../README.md)
- `src/cyf/robust_frame.h` — 另一种分帧方案，使用头尾字节、转义与 CRC8（文档待补）
- `src/cyf/crc8.h` — 可叠加在 COBS 帧内的 CRC8 校验（文档待补）
- `src/cyf/fixed_buffer.h` — `Encode` 模板重载返回的栈缓冲区（文档待补）
