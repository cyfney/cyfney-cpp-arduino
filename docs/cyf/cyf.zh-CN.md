# 版本常量（`cyf.h`）

`cyfney-cpp` 的编译期版本常量。

## 目录

- [快速上手](#快速上手)
- [API](#api)
- [配置](#配置)
- [平台说明](#平台说明)
- [示例](#示例)

## 快速上手

```cpp
#include "cyf.h"  // required first: Arduino locates cyfney-cpp through it, so the "cyf/..." headers below resolve
void setup() {
  Serial.begin(115200);
  Serial.print("cyfney-cpp ");
  Serial.println(cyf::kVersionString);
}

void loop() {}
```

输出（串口监视器 115200）：

```text
cyfney-cpp 5.5.1
```

## API

所有常量位于命名空间 `cyf`，均为 `constexpr`。

| 常量 | 类型 | 值（v5.5.1） | 含义 |
| ---- | ---- | ----------- | ---- |
| `kVersionMajor` | `uint32_t` | `5` | 主版本号 |
| `kVersionMinor` | `uint32_t` | `5` | 次版本号 |
| `kVersionPatch` | `uint32_t` | `0` | 修订号 |
| `kVersion` | `uint32_t` | `0x050501` | 数值形式 `0xMMmmpp`，便于编译期比较 |
| `kVersionString` | `const char*` | `"5.5.1"` | 字符串形式，便于打印 |

## 配置

无宏，也无编译期选项；版本值随发布版本固定。

## 平台说明

- **仅包含 `<stdint.h>`**。
- **C++11**：`constexpr` 需要 C++11 或更高。
- **包含顺序**：若 sketch 同时包含其他 `cyf/` 头文件，请将 `#include "cyf.h"` 置于首行，以保证 Arduino 库发现机制定位本库。

## 示例

所有随库示例均包含 `cyf.h`，见根 [README](../../README.zh-CN.md) 的示例索引。
