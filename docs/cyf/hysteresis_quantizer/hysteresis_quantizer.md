# HysteresisQuantizer (`cyf/hysteresis_quantizer.h`)

Quantizes a numeric input into discrete levels with hysteresis, so small fluctuations around a threshold do not cause repeated level changes.

## Table of Contents

- [Quick Start](#quick-start)
- [How It Works](#how-it-works)
- [API](#api)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

Compile and upload the complete sketch [`examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino`](../../../examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino) to Arduino UNO, then open the Serial Monitor at **115200 baud**:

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

Constructor arguments: `min_value=0` and `max_value=100` set the input range; `levels=10` divides it into 10 bands numbered `0` to `9`, each of width `(100 - 0) / 10 = 10`; `divisor=2` sets the hysteresis to `step / divisor = 10 / 2 = 5` (minimum `1`), creating a deadband around level transitions.

Output on Arduino UNO (values vary with the random input):

```text
00.00.00.000 I hysteresis_quantizer.ino:10 setup] Hysteresis Quantizer Demo
00.00.00.001 I hysteresis_quantizer.ino:18 loop] input: 23, pre_level: 0, level: 2
00.00.00.507 I hysteresis_quantizer.ino:18 loop] input: 75, pre_level: 2, level: 7
```

## How It Works

- The input range `[min_value, max_value]` is divided into `levels` equal bands, numbered `0` to `levels - 1`; `0` is the lowest band and `levels - 1` is the highest. Inputs outside the range are clamped to its endpoints before quantization.
- A raw level is computed as `(value - min_value) * levels / (max_value - min_value)`, capped at `levels - 1`.
- The current level changes only when the input crosses a shifted threshold: upward moves require `value >= min_value + range * level / levels + hysteresis_`; downward moves require `value <= min_value + range * (level - 1) / levels - hysteresis_`.
- `hysteresis_` is `(max_value - min_value) / levels / divisor`, with a minimum of `1` (so `divisor` controls hysteresis as a fraction of one step). A larger `divisor` means tighter thresholds and more frequent switching; a smaller `divisor` means wider deadbands.
- The level is always in the range `0` to `levels - 1`: the initial level is `0`, and `Reset()` returns it to `0`.

## API

All members are `inline` and `noexcept`.

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| Constructor | `HysteresisQuantizer(T min_value, T max_value, uint32_t levels, T divisor) noexcept` | Configures the input range, number of levels, and hysteresis divisor; starts at level `0` |
| `Update` | `uint32_t Update(T value) noexcept` | Feeds one sample and returns the (possibly updated) level, in the range `0` to `levels - 1` |
| `Reset` | `void Reset() noexcept` | Resets the current level to `0` |
| `level` | `uint32_t level() const noexcept` | Current discrete level, in the range `0` to `levels - 1` |
| `value` | `T value() const noexcept` | Representative value of the current level: `min_value + (max_value - min_value) * level / levels` |

## Configuration

| Parameter | Meaning | Constraint |
| --------- | ------- | ---------- |
| `T` | Numeric type for range, input, and hysteresis | Must support `+`, `-`, `*`, `/`, and comparisons; integer types are typical on AVR |
| `min_value`, `max_value` | Input range | `max_value > min_value`, caller's responsibility (no runtime check) |
| `levels` | Number of discrete levels; levels are numbered `0` to `levels - 1` | `> 0`, caller's responsibility |
| `divisor` | Hysteresis divider relative to one step | `> 0`, caller's responsibility; hysteresis is at least `1` |

`Update()` computes `(value - min_value) * levels`, so choose `T` and the range such that this product does not overflow.

## Platform Notes

- **Includes only `<stdint.h>`**.
- **Integer arithmetic on AVR**: prefer integer `T` (e.g. `int`, `int32_t`) to avoid software floating point. The example uses `int` with `0..100` scaled values.
- **No dynamic allocation**: all state is stored in the object.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

- [`examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino`](../../../examples/hysteresis_quantizer/hysteresis_quantizer/hysteresis_quantizer.ino) — feeds random values in `0..99` into `HysteresisQuantizer<int>(0, 100, 10, 2)` every 500 ms and prints the previous and new level.

## See Also

- [TimedMajorityFilter](../timed_majority_filter/timed_majority_filter.md) — time-windowed majority voting for noisy discrete states
