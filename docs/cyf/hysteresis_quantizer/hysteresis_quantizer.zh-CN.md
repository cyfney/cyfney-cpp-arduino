# 带回差量化器（`cyf/hysteresis_quantizer.h`）

把数值输入量化为离散档位，并加入回差（hysteresis），避免阈值附近的微小波动引发档位反复跳变。

## 目录

- [快速上手](#快速上手)
- [工作原理](#工作原理)
- [API](#api)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)
- [参见](#参见)

## 快速上手

编译并烧录完整示例 [`examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino`](../../../examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino) 到 Arduino UNO，打开串口监视器，波特率设为 **115200**：

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
#include "cyf/hysteresis_quantizer.h"
#include "cyf/log.h"

// (min_value, max_value, levels, divisor): range 0..100 into 10 levels (step 10); hysteresis = step / divisor = 10 / 2 = 5
cyf::HysteresisQuantizer<int> g_hysteresis_quantizer(0, 100, 10, 2);

void setup() {
  Serial.begin(115200);
  CLOGI("Hysteresis Quantizer Demo");
  randomSeed(analogRead(0));
}

void loop() {
  int input = random(0, 100);
  int pre_level = g_hysteresis_quantizer.level();
  int level = g_hysteresis_quantizer.Update(input);
  CLOGI("input: %d, pre_level: %d, level: %d", input, pre_level, level);
  delay(500);
}
```

构造函数参数：`min_value=0` 与 `max_value=100` 指定输入区间；`levels=10` 将其划分为编号 `0` 至 `9` 的 10 个档位，每档宽度为 `(100 - 0) / 10 = 10`；`divisor=2` 使回差为 `step / divisor = 10 / 2 = 5`（最小为 `1`），在档位切换处形成死区。

Arduino UNO 上的实测输出（数值随随机输入变化）：

```text
00.00.00.000 I hysteresis_quantizer.ino:10 setup] Hysteresis Quantizer Demo
00.00.00.001 I hysteresis_quantizer.ino:18 loop] input: 23, pre_level: 0, level: 2
00.00.00.507 I hysteresis_quantizer.ino:18 loop] input: 75, pre_level: 2, level: 7
```

## 工作原理

- 输入区间 `[min_value, max_value]` 被划分为 `levels` 个等宽档位，编号为 `0` 至 `levels - 1`（`0` 为最低档，`levels - 1` 为最高档）；超出区间的输入先被限制到端点。
- 原始档位按 `(value - min_value) * levels / (max_value - min_value)` 计算，上限为 `levels - 1`。
- 当前档位仅在输入越过平移后的阈值时才变化：向上需满足 `value >= min_value + range * level / levels + hysteresis_`；向下需满足 `value <= min_value + range * (level - 1) / levels - hysteresis_`。
- `hysteresis_` 为 `(max_value - min_value) / levels / divisor`，最小取 `1`（即 `divisor` 表示一个档位宽度的几分之一）。`divisor` 越大，阈值越紧、切换越频繁；越小则死区越宽。
- 档位始终位于 `0` 至 `levels - 1` 范围内：初始档位为 `0`，`Reset()` 将其恢复为 `0`。

## API

所有成员均为 `inline` 且 `noexcept`。

| 成员 | 签名 | 含义 |
| ---- | ---- | ---- |
| 构造函数 | `HysteresisQuantizer(T min_value, T max_value, uint32_t levels, T divisor) noexcept` | 配置输入区间、档位数与回差除数；初始档位为 `0` |
| `Update` | `uint32_t Update(T value) noexcept` | 喂入一个样本，返回更新后的（或保持不变的）档位，取值范围 `0` 至 `levels - 1` |
| `Reset` | `void Reset() noexcept` | 将当前档位重置为 `0` |
| `level` | `uint32_t level() const noexcept` | 当前离散档位，取值范围 `0` 至 `levels - 1` |
| `value` | `T value() const noexcept` | 当前档位的代表值：`min_value + (max_value - min_value) * level / levels` |

## 配置

| 参数 | 含义 | 约束 |
| ---- | ---- | ---- |
| `T` | 区间、输入与回差的数值类型 | 需支持 `+`、`-`、`*`、`/` 与比较；AVR 上通常使用整数类型 |
| `min_value`、`max_value` | 输入区间 | `max_value > min_value`，调用方保证（无运行时检查） |
| `levels` | 离散档位数，档位编号为 `0` 至 `levels - 1` | `> 0`，调用方保证 |
| `divisor` | 相对单个档位宽度的回差除数 | `> 0`，调用方保证；回差最小为 `1` |

`Update()` 会计算 `(value - min_value) * levels`，须确保 `T` 及区间取值不会使该乘积溢出。

## 平台说明

- **仅包含 `<stdint.h>`**。
- **AVR 整数运算**：优先使用整数类型 `T`（如 `int`、`int32_t`），避免软件浮点开销；示例使用 `int` 和 `0..100` 的缩放值。
- **无动态分配**：所有状态保存在对象内部。
- **包含顺序**：sketch 中先包含 `"cyf.h"`，以保证 Arduino 库发现机制链接本库。

## 示例

- [`examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino`](../../../examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino) —— 每 500 ms 向 `HysteresisQuantizer<int>(0, 100, 10, 2)` 喂入 `0..99` 的随机值，打印更新前后的档位。

## 参见

- [TimedMajorityFilter](../timed_majority_filter/timed_majority_filter.zh-CN.md) —— 面向噪声离散状态的时间窗口多数表决
