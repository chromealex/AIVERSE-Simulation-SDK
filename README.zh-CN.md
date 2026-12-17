<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/on-dark.svg">
  <img src="docs/brand/on-light.svg" width="540" alt="Simulation SDK for AIVERSE ENGINE">
</picture>

[English](README.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Português](README.pt-BR.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · **简体中文**

# AIVERSE Simulation SDK

用于排队与流程实验的 C++20 工具包，由 AIVERSE SDK 系列共享。它分为两层：

- **教学模型**（[`Aiverse::Simulation`](docs/ecs-scenarios.md)）：使用 AIVERSE ECS 的纯头文件库。引擎世界保存每个服务台和每条通道的状态。可以用汇总的
  请求数量比较仓库的两种人员方案，或研究一个大学服务台。
- **流程场景**（`Aiverse::SimulationScenario`、`aiverse-sim`）：基于 AIVERSE
  引擎离散事件求解器 `aiverse::lib::process`（资源池、产能日历、优先级、配对
  比较）的 JSON 场景格式和命令行工具。求解器不会复制到这里：`engine.lock.json`
  锁定引擎版本，CMake 下载这些头文件并逐个校验 SHA-256。将 `AIVERSE_ROOT` 设为
  AIVERSE 的检出目录即可就地使用并离线构建；设置
  `-DAIVERSE_SIMULATION_WITH_PROCESS=OFF` 则只构建教学模型。

Simulation SDK 也是 AIVERSE Studio 插件（Studio `>=4.0.0 <5.1.0`）：从
[目录](https://github.com/chromealex/AIVERSE-PACKAGES/tree/main/plugins)安装 **Simulation SDK**，即可使用沙箱中的
**场景**窗口以及 MCP 工具 `simulation_sdk_run`、`simulation_sdk_compare` 和 `simulation_sdk_examples`。它们用
WebAssembly 运行同一个求解器。详见 [docs/studio-plugin.md](docs/studio-plugin.md)。

## 本地运行

使用 CMake 3.20 或更高版本以及 C++20 编译器。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## 流程场景

`aiverse-sim` 读取场景 JSON（模式 1，与 Hospital SDK 相同的格式）并输出 JSON
报告。时间是你自选单位的整数；字段名中的 `Ms` 后缀为兼容而保留。

```sh
./build/aiverse-sim run examples/scenarios/help_desk.json
./build/aiverse-sim compare examples/scenarios/baseline.json \
    examples/scenarios/extra_counter.json --repeats 20 --seed 7
```

`help_desk.json` 把下文的大学服务台写成了场景，报告的等待时间相同（平均 2）。
比较场景让 24 位访客依次经过接待台和服务窗口，窗口容量在休息期间减少一个位置。
增加窗口的方案在 20 次配对运行中把平均等待降低了 17 个单位。这些是合成结果，
不是预测。

在 C++ 中链接 `Aiverse::SimulationScenario` 并包含
`<aiverse/simulation/scenario_json.hpp>`：`parse_text`、`parse`、`run` 和
`compare`。`parse_text` 拒绝重复键；`parse` 以 `std::invalid_argument` 拒绝未知
字段、非整数以及超出求解器限制的值。`<aiverse/simulation/process.hpp>` 以
`aiverse::simulation::process::lib` 公开求解器，并通过 `from_campus` 把服务台
来访转换为场景。测试会检查两者给出相同的等待时间。

## 仓库人员配置实验

一个 24 分钟的班次在 A 通道收到一批大宗货物。第 4–9 分钟内每分钟到达六个请求。
增加人手能否防止通道被占满？B 保持均衡，C 暂停服务四分钟，D 周期性地收到成批
请求。构建后运行两个场景：

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| 方案 | 到货期间 A 的服务上限 | A 之外请求的峰值 | A 之外有请求的分钟数 |
|---|---:|---:|---:|
| [基准](examples/warehouse.csv) | 3/分钟 | 8 | 6 |
| [增加人手](examples/warehouse_staffed.csv) | 5/分钟 | 0 | 0 |

只有 A 的服务上限发生变化。这些结果描述的是合成场景，而不是实测的仓库表现。

包含 `<aiverse/simulation/warehouse.hpp>`，并向 `simulate` 传入 8–60 行
`aiverse::simulation::warehouse::Demand`。每行按 A–D 顺序包含四个到达数和四个
服务上限。每个通道开始时为空。模型每分钟加入到达的请求，按服务上限完成处理，
然后最多把十个待处理请求放进通道。其余请求在通道外等待并顺延到下一分钟。通道
满时请求不会消失。所有数量都是汇总值，不模拟个体移动。

返回的行包含 `completed`、`queued` 和 `upstream`。无效的时间范围和负数会抛出
`std::invalid_argument`。超出 `int` 范围的待处理数会抛出 `std::overflow_error`。
双参数的 `write_csv(stream, plan)` 会在输出任何行之前校验整个方案。它输出的与
Vision 兼容的 CSV（[模式 v1](docs/csv-schema.md)）从第 0 分钟开始，表头为
`minute,A,B,C,D`，只包含每分钟结束时通道内的队列（0–10）。读数为 10 的通道外
可能还有请求在等待。演示程序把这部分摘要输出到标准错误，使其不进入 CSV。

## 大学服务台

示例来访分别在第 0、2、4 和 15 分钟开始，服务分别需要 5、4、3 和 2 分钟。预期
输出：

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

试着把第三次到达从第 4 分钟移到第 9 分钟。重新运行示例之前，先预测哪些等待
时间会改变。

### 服务台库的约定

通过 CMake 的 `add_subdirectory` 链接仅头文件目标 `Aiverse::Simulation`，或安装
本项目并使用 `find_package(AiverseSimulation 0.3)`，然后包含
`<aiverse/simulation/campus.hpp>`。
函数 `aiverse::simulation::campus::simulate` 接受一个来访 span。每次来访以从
开门起的整数分钟给出到达时间和服务时长。由一名工作人员按顺序接待学生，同时到达
时保持输入顺序。没有休息或中断。等待时间不包括服务时间。

到达时间必须非负且不递减。时长必须为正。无效值会抛出 `std::invalid_argument`。
离开时间超出有符号 64 位分钟范围会抛出 `std::overflow_error`。空的一天返回空的
等待列表和为零的汇总值。

## 通道汇总占用测试数据

运行 `./build/aisle_demo` 可输出[示例 CSV](examples/aisle_load.csv)。独立头文件
`<aiverse/simulation/aisle_load.hpp>` 提供
`aiverse::simulation::aisle_load::at(minute)` 和 `write_csv(stream, minutes)`。
每行从第 0 分钟开始记录四个 0 到 10（含）的合成计数。数据每 24 分钟重复一次。
A 为逐渐升降，B 为恒定基线，C 为四分钟的激增，D 为交替负载。计数直接生成，
不包含个体实体或移动。这些人工模式用于检验预测行为，而不代表真实仓库中的
准确性。

## 许可证

MIT。参见 [LICENSE](LICENSE)。
