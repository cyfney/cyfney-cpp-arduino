# Version (`cyf.h`)

Compile-time version constants for `cyfney-cpp`.

## Table of Contents

- [Quick Start](#quick-start)
- [API](#api)
- [Configuration](#configuration)
- [Platform Notes](#platform-notes)
- [Examples](#examples)

## Quick Start

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
void setup() {
  Serial.begin(115200);
  Serial.print("cyfney-cpp ");
  Serial.println(cyf::kVersionString);
}

void loop() {}
```

Output (serial monitor at 115200):

```text
cyfney-cpp 5.5.1
```

## API

All constants live in namespace `cyf` and are `constexpr`.

| Constant | Type | Value (v5.5.1) | Meaning |
| -------- | ---- | -------------- | ------- |
| `kVersionMajor` | `uint32_t` | `5` | Major version |
| `kVersionMinor` | `uint32_t` | `5` | Minor version |
| `kVersionPatch` | `uint32_t` | `0` | Patch version |
| `kVersion` | `uint32_t` | `0x050501` | Numeric form `0xMMmmpp` for compile-time comparisons |
| `kVersionString` | `const char*` | `"5.5.1"` | Null-terminated string form for printing |

## Configuration

No macros or build options. Version values are fixed per release.

## Platform Notes

- **Includes only `<stdint.h>`**.
- **C++11**: `constexpr` requires C++11 or later.
- **Include order**: when a sketch also includes other `cyf/` headers, keep `#include "cyf.h"` first for Arduino library discovery.

## Examples

All bundled sketches include `cyf.h`; see the example index in the root [README](../../README.md).
