# TimedMajorityFilter (`cyf/timed_majority_filter.h`)

Accumulates distinct `FrameType` values over a time window and yields the unique most frequent value via `Flush()` once the window has elapsed. Intended for debouncing noisy discrete states (e.g. a sensor or received frame type).

## Table of Contents

- [Quick Start](#quick-start)
- [How It Works](#how-it-works)
- [API](#api)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)
- [See Also](#see-also)

## Quick Start

Compile and upload the complete sketch [`examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino`](../../../examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino) to Arduino UNO, then open the Serial Monitor at **115200 baud**:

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

Output on Arduino UNO (first 4 s):

```text
00.00.00.000 I timed_majority_filter.ino:16 setup] Timed Majority Filter Demo
00.00.02.002 I timed_majority_filter.ino:37 loop] majority decision: 0 (true state: 0)
00.00.04.206 I timed_majority_filter.ino:37 loop] majority decision: 0 (true state: 0)
```

## How It Works

- **Distinct-value table**: `Push()` compares the incoming frame against stored `FrameType` entries using `operator==`, incrementing its count if found or adding a new entry otherwise. At most `MaxDistinct` distinct values are tracked; further distinct values are silently dropped.
- **Window anchor**: the timer starts when the table transitions from empty to non-empty. A `Flush()` called before `timeout` elapses returns `false` and does not clear the table or restart the timer.
- **Decision rule**: once `Elapsed(now, last_time_) >= timeout`, `Flush()` clears the table and returns `true` only if there is a unique winner whose count is `>= min_count_` and strictly greater than the second-highest count. Ties and insufficient counts return `false`.
- **No restart after timeout**: because `Flush()` clears the table, the next window starts with the first `Push()` after that call.

## API

| Member | Signature | Meaning |
| ------ | --------- | ------- |
| Constructor | `constexpr TimedMajorityFilter(TimeType timeout, TimeGetter getter, uint16_t min_count = 1)` | Configures window length, time getter, and minimum sample count |
| `Push` | `void Push(const FrameType& frame)` | Records one sample; starts the window if the table was empty |
| `Flush` | `bool Flush(FrameType& out)` | Uses `getter_()` as `now`; writes the winning value to `out` and returns `true` on a decision |
| `Flush` | `bool Flush(TimeType now, FrameType& out)` | Same with an explicit timestamp, useful for deterministic tests |
| `set_timeout` | `void set_timeout(TimeType timeout) noexcept` | Changes the window length used by later `Flush()` calls |
| `set_min_count` | `void set_min_count(uint16_t min_count) noexcept` | Changes the minimum sample count used by later `Flush()` calls |
| `Reset` | `void Reset()` | Clears accumulated samples without changing configuration |

Copy construction and copy assignment are deleted.

## Configuration

| Parameter | Meaning | Constraint |
| --------- | ------- | ---------- |
| `FrameType` | Value being voted on | Default-constructible and comparable with `operator==` |
| `TimeType` | Window and timestamp type | Supports subtraction (`now - last`); `uint32_t` with `millis()` is typical |
| `TimeGetter` | Callable returning `TimeType` | Invoked on the first `Push()` of a window and by `Flush(out)` |
| `MaxDistinct` | Maximum distinct values tracked | `uint8_t`, default `8`; must be `> 0` (backed by `FixedBuffer`) |
| `timeout` | Window length in `TimeType` units | Caller's responsibility; `set_timeout()` affects later `Flush()` calls |
| `min_count` | Minimum count for a decision | Caller's responsibility; `set_min_count()` affects later `Flush()` calls |

`FrameType` counters are `uint16_t`, so more than 65535 identical samples in one window overflow.

## Platform Notes

- **No dynamic allocation**: entries live in a `FixedBuffer<Entry, MaxDistinct>` inside the object.
- **AVR**: `uint32_t (*)()` bound to `millis()` avoids floating point; note that `millis()` wraps roughly every 49.7 days, and subtraction in `Elapsed()` handles wrap-around for windows shorter than that.
- **C++11**: `constexpr` constructor requires C++11 or later.
- **Include order**: include `"cyf.h"` first in sketches so Arduino's library discovery links this library.

## Examples

- [`examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino`](../../../examples/timed_majority_filter/timed_majority_filter/timed_majority_filter.ino) — simulates a 70 % / 30 % noisy binary sensor over 2 s windows and prints the majority decision.

## See Also

- [HysteresisQuantizer](../hysteresis_quantizer/hysteresis_quantizer.md) — level quantization with hysteresis for continuous inputs
