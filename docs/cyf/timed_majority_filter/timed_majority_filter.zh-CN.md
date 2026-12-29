# 定时多数表决滤波器（`cyf/timed_majority_filter.h`）

在时间窗口内累积不同的 `FrameType` 值，窗口结束后通过 `Flush()` 输出唯一出现次数最多的值，适用于噪声离散状态（如传感器状态或接收到的帧类型）的去抖。

## 目录

- [快速上手](#快速上手)
- [工作原理](#工作原理)
- [API](#api)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

编译并烧录完整示例 [`examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino`](../../../examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino) 到 Arduino UNO，打开串口监视器，波特率设为 **115200**：

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/log.h"
#include "cyf/timed_majority_filter.h"

namespace {
constexpr uint32_t kWindowMs = 2000;
constexpr uint16_t kMinCount = 5;

cyf::TimedMajorityFilter<uint8_t, uint32_t, uint32_t (*)()> g_filter(kWindowMs, millis, kMinCount);

uint8_t g_true_state = 0;
}  // namespace

void setup() {
  Serial.begin(115200);
  CLOGI("Timed Majority Filter Demo");
  randomSeed(analogRead(0));
}

void loop() {
  // Simulate a noisy sensor reading: 70% of samples match the true state,
  // 30% are flipped. The filter should recover the true state as the
  // majority value once the 2 s window elapses.
  const uint8_t noisy = (random(100) < 70) ? g_true_state : static_cast<uint8_t>(1 - g_true_state);
  g_filter.Push(noisy);

  // Flip the true state occasionally so the filter's debounce is visible.
  static uint32_t s_next_flip_ms = 8000;
  if (millis() >= s_next_flip_ms) {
    g_true_state ^= 1;
    s_next_flip_ms = millis() + 8000;
    CLOGI("true state flipped to %u", g_true_state);
  }

  uint8_t decision = 0;
  if (g_filter.Flush(decision)) {
    CLOGI("majority decision: %u (true state: %u)", decision, g_true_state);
  }

  delay(200);
}
```

Arduino UNO 上的实测输出（前 4 秒）：

```text
00.00.00.000 I timed_majority_filter.ino:16 setup] Timed Majority Filter Demo
00.00.02.002 I timed_majority_filter.ino:37 loop] majority decision: 0 (true state: 0)
00.00.04.206 I timed_majority_filter.ino:37 loop] majority decision: 0 (true state: 0)
```

## 工作原理

- **不同值表**：`Push()` 用 `operator==` 将新样本与已存 `FrameType` 条目比较，命中则计数加一，否则新增条目；最多跟踪 `MaxDistinct` 个不同值，其余不同值被静默丢弃。
- **窗口锚点**：计时从表由空变为非空时开始。窗口未到 `timeout` 时的 `Flush()` 返回 `false`，不清空表，也不重启计时。
- **判决规则**：当 `Elapsed(now, last_time_) >= timeout` 时，`Flush()` 清空表，仅当存在唯一最高票且票数 `>= min_count_` 并严格大于次高票时，才写入 `out` 并返回 `true`；平票或票数不足时返回 `false`。
- **超时后不自动重启**：由于 `Flush()` 已清空表，下一个窗口从之后首次 `Push()` 开始。

## API

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| 构造函数 | `constexpr TimedMajorityFilter(TimeType timeout, TimeGetter getter, uint16_t min_count = 1)` | 配置窗口长度、时间获取器与最小样本数 |
| `Push` | `void Push(const FrameType& frame)` | 记录一个样本；表为空时启动窗口 |
| `Flush` | `bool Flush(FrameType& out)` | 以 `getter_()` 作为 `now`；做出判决时写入 `out` 并返回 `true` |
| `Flush` | `bool Flush(TimeType now, FrameType& out)` | 同上，但显式传入时间戳，便于确定性测试 |
| `set_timeout` | `void set_timeout(TimeType timeout) noexcept` | 修改后续 `Flush()` 使用的窗口长度 |
| `set_min_count` | `void set_min_count(uint16_t min_count) noexcept` | 修改后续 `Flush()` 使用的最小样本数 |
| `Reset` | `void Reset()` | 清空已累积样本，不改变配置 |

拷贝构造与拷贝赋值已删除。

## 配置

| 参数 | 含义 | 约束 |
| ---- | ---- | ---- |
| `FrameType` | 被表决的值类型 | 可默认构造且支持 `operator==` |
| `TimeType` | 窗口与时间戳类型 | 支持减法（`now - last`）；配合 `millis()` 通常用 `uint32_t` |
| `TimeGetter` | 返回 `TimeType` 的可调用对象 | 在每个窗口首次 `Push()` 及 `Flush(out)` 时调用 |
| `MaxDistinct` | 最多跟踪的不同值数量 | `uint8_t`，默认 `8`；必须 `> 0`（底层为 `FixedBuffer`） |
| `timeout` | 窗口长度（`TimeType` 单位） | 调用方保证；`set_timeout()` 影响后续 `Flush()` |
| `min_count` | 判决所需最小票数 | 调用方保证；`set_min_count()` 影响后续 `Flush()` |

`FrameType` 的计数器为 `uint16_t`，同一窗口内相同样本超过 65535 个会溢出。

## 平台说明

- **无动态分配**：条目存放在对象内部的 `FixedBuffer<Entry, MaxDistinct>` 中。
- **AVR**：`uint32_t (*)()` 绑定 `millis()` 无需浮点；`millis()` 约每 49.7 天回绕，`Elapsed()` 的减法在窗口短于该周期时可正确处理回绕。
- **C++11**：`constexpr` 构造函数需要 C++11 或更高。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

- [`examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino`](../../../examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino) —— 模拟 70 % / 30 % 噪声的二值传感器，按 2 秒窗口输出多数判决。

## 参见

- [HysteresisQuantizer](../hysteresis_quantizer/hysteresis_quantizer.zh-CN.md) —— 面向连续输入的带回差档位量化
