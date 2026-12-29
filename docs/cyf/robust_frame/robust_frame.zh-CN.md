# 鲁棒分帧（`cyf/robust_frame.h`）

使用 `0xAA` / `0x55` 头尾定界、字节转义与 CRC8 校验的二进制分帧编解码器，用于检测损坏并在错误流后重新同步。

## 目录

- [快速上手](#快速上手)
- [帧格式](#帧格式)
- [API](#api)
  - [编码器](#编码器)
  - [解码器](#解码器)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

编译并烧录完整往返示例 [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) 到 Arduino UNO，打开串口监视器，波特率设为 **115200**：

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/log.h"
#include "cyf/robust_frame.h"

namespace {
constexpr size_t kMaxPayloadSize = 20;
cyf::robust_frame::Decoder<kMaxPayloadSize> g_decoder;
}  // namespace

void setup() {
  Serial.begin(115200);
  CLOGI("Robust Frame Example");
  randomSeed(analogRead(0));
}

void loop() {
  static uint32_t s_count = 0;
  CLOGI("---");
  CLOGI("count: %" PRIu32, s_count++);

  const size_t data_length = random(1, kMaxPayloadSize);
  CLOGI("data length: %u", data_length);
  uint8_t data[data_length] = {0};
  {
    String data_str;
    for (size_t i = 0; i < data_length; ++i) {
      data[i] = random(0xFF);
      data_str += "0x";
      data_str += String(data[i], HEX);
      data_str += " ";
    }

    CLOGI("data: %s", data_str.c_str());
  }

  auto frame = cyf::robust_frame::Encode<kMaxPayloadSize>(data, data_length);
  if (frame.size() == 0) {
    CLOGE("Error: encode failed");
    while (true);
  }
  size_t index = 0;
  bool got_decoded_data = false;

  for (; index < frame.size(); index++) {
    auto decoded_data = g_decoder.Decode(frame[index]);

    if (decoded_data.data() != nullptr) {
      if (got_decoded_data) {
        CLOGE("Error: got decoded data twice");
        while (true)
          ;
      }

      got_decoded_data = true;

      if (decoded_data.length() != data_length) {
        CLOGE("Error: data length mismatch");
        while (true)
          ;
      }

      if (0 != memcmp(data, decoded_data.data(), decoded_data.length())) {
        CLOGE("Error: data mismatch");
        while (true)
          ;
      }
    }
  }

  if (index != frame.size()) {
    CLOGE("Error: incomplete frame");
    while (true);
  }

  if (!got_decoded_data) {
    CLOGE("Error: no decoded data");
    while (true);
  }

  CLOGI("Success");

  delay(1000);
}
```

Arduino UNO 上的实测输出（载荷字节随机）：

```text
00.00.00.000 I robust_frame.ino:12 setup] Robust Frame Example
00.00.00.001 I robust_frame.ino:18 loop] ---
00.00.00.004 I robust_frame.ino:19 loop] count: 0
00.00.00.008 I robust_frame.ino:22 loop] data length: 16
00.00.00.017 I robust_frame.ino:33 loop] data: 0xa2 0x6b 0x60 ...
00.00.00.024 I robust_frame.ino:77 loop] Success
```

## 帧格式

```text
0xAA [转义后的载荷] [转义后的 CRC8] 0x55
```

- **帧头 / 帧尾**：`0xAA` 标识帧起始，`0x55` 标识帧结束。
- **转义**：载荷或 CRC 中出现的 `0xAA`、`0x55`、`0xDB` 均以前缀 `0xDB` 转义，并将被转义字节与 `0x20` 异或。因此帧体中不会出现裸帧头或帧尾字节。
- **CRC8**：由 `cyf::crc8::Calculate()` 对未转义载荷计算，转义后追加在帧尾之前。
- **最坏情况长度**：`MaxEncodedLength(n) = 1 + (n + 1) * 2 + 1`，即帧头 + 载荷与 CRC 每字节最多 2 字节 + 帧尾。缓冲区重载要求输出容量不小于该值。
- **解码状态机**：`kSyncHeader` → `kCollectData` / `kUnescape` → `kFrameParsed`。CRC 不匹配、非法转义、意外帧头或缓冲区满时，解码器重置并在下一个 `0xAA` 重新同步；不提供错误码，损坏帧仅表现为不产出 `BufferView`。
- **最小载荷**：解码器在遇到帧尾前要求至少两个未转义字节（载荷 + CRC），因此空载荷无法被解码。

## API

### 编码器

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| `MaxEncodedLength` | `constexpr inline size_t MaxEncodedLength(size_t data_length) noexcept` | 含头尾的编码帧长度上界 |
| `Encode`（缓冲区） | `inline size_t Encode(const uint8_t* data, size_t length, uint8_t* out_buffer, size_t out_capacity) noexcept` | 写入 `out_buffer`；返回帧长度，`data`/`out_buffer` 为空或容量不足时返回 `0` |
| `Encode`（FixedBuffer） | `template <size_t MaxPayloadSize> inline FixedBuffer<uint8_t, MaxEncodedLength(MaxPayloadSize)> Encode(const uint8_t* data, size_t length) noexcept` | 返回栈上 `FixedBuffer`，其 `size()` 即帧长度；`length > MaxPayloadSize` 时返回空缓冲 |
| `Encode`（Stream） | `inline void Encode(const uint8_t* data, size_t length, Stream& stream) noexcept`（仅 Arduino） | 直接向 `Stream` 写入帧头、转义载荷、转义 CRC 与帧尾 |

模板重载的 `MaxPayloadSize` 必须 `> 0`（`static_assert`）。`Stream` 重载需要 `<Stream.h>`，且不检查写入是否失败。

### 解码器

```cpp
template <size_t MaxPayloadSize>
class Decoder {
 public:
  Decoder() noexcept = default;
  void Reset() noexcept;
  BufferView Decode(uint8_t byte) noexcept;
};
```

- `Decode(byte)` 每次消费一个字节；仅当收到完整且 CRC 校验通过的帧时，返回 `data()` 非空的 `BufferView`。视图指向解码器内部的 `FixedBuffer<uint8_t, MaxPayloadSize + 1>`，仅在下一次 `Decode()` 之前有效；需要跨调用保留时须自行拷贝。
- `Reset()` 放弃进行中的帧，回到 `kSyncHeader`。
- `MaxPayloadSize` 必须 `> 0`（`static_assert`）；解码器不可拷贝。

## 配置

| 参数 | 含义 | 约束 |
| ---- | ---- | ---- |
| `MaxPayloadSize` | 可接受的最大载荷字节数 | `> 0`，由 `Encode<MaxPayloadSize>` 与 `Decoder<MaxPayloadSize>` 的 `static_assert` 强制 |

解码器内部缓冲区为 `MaxPayloadSize + 1` 字节（额外 1 字节存放 CRC）。

## 平台说明

- **`Stream` 重载**：`Encode` 可直接写入 `Stream`；缓冲区重载、`FixedBuffer` 重载与 `Decoder` 不使用 `Stream`。
- **无动态分配**：缓冲区由调用方提供或内嵌于对象。AVR 上设置 `MaxPayloadSize` 时需留出 SRAM/栈余量。
- **AVR CRC 表在 flash 中**：`crc8.h` 通过 `PROGMEM` 存放 256 字节查表。
- **C++11**：`constexpr` 与 `static_assert` 需要 C++11 或更高。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

- [`examples/robust_frame/robust_frame/robust_frame.ino`](../../../examples/robust_frame/robust_frame/robust_frame.ino) —— 生成长度 `1..19` 的随机载荷，以 `Encode<20>()` 编码，逐字节喂给 `Decoder<20>`，校验长度与逐字节一致性。

## 参见

- [COBS](../cobs/cobs.zh-CN.md) —— 另一种分帧方案，使用单个 `0x00` 分隔符，无转义与 CRC
- [CRC8](../crc8/crc8.zh-CN.md) —— 本模块使用的校验和
- [BufferView](../buffer_view/buffer_view.zh-CN.md) —— `Decode()` 的返回类型
- [FixedBuffer](../fixed_buffer/fixed_buffer.zh-CN.md) —— 模板 `Encode` 重载返回的栈缓冲区
