<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/on-dark.svg">
  <img src="docs/brand/on-light.svg" width="540" alt="Simulation SDK for AIVERSE ENGINE">
</picture>

[English](README.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Português](README.pt-BR.md) · [日本語](README.ja.md) · **한국어** · [简体中文](README.zh-CN.md)

# AIVERSE Simulation SDK

대기열과 프로세스 실험을 위한 C++20 도구 모음으로, AIVERSE SDK 제품군이 함께
사용합니다. 두 개의 계층이 있습니다.

- **학습용 모델**([`Aiverse::Simulation`](docs/ecs-scenarios.md)): AIVERSE ECS를 사용하는 헤더 전용 라이브러리입니다.
  엔진 월드에서 각 창구와 통로의 상태를 관리합니다. 집계된 요청 수로 창고의 두 인력 계획을 비교하거나 대학 도움 데스크
  하나를 살펴볼 수 있습니다.
- **프로세스 시나리오**(`Aiverse::SimulationScenario`, `aiverse-sim`): AIVERSE
  엔진의 이산 사건 솔버 `aiverse::lib::process`(리소스 풀, 용량 캘린더, 우선순위,
  쌍 비교) 위에 만든 JSON 시나리오 형식과 명령줄 도구입니다. 솔버는 여기에
  복사하지 않습니다. `engine.lock.json`이 엔진 리비전을 고정하고, CMake가 해당
  헤더를 받아 각 SHA-256을 검증합니다. `AIVERSE_ROOT`에 AIVERSE 체크아웃을
  지정하면 그 자리의 헤더로 오프라인 빌드할 수 있고,
  `-DAIVERSE_SIMULATION_WITH_PROCESS=OFF`를 지정하면 학습용 모델만 빌드합니다.

Simulation SDK는 AIVERSE Studio 플러그인이기도 합니다(Studio `>=4.0.0 <5.1.0`).
[카탈로그](https://github.com/chromealex/AIVERSE-PACKAGES/tree/main/plugins)에서 **Simulation SDK**를 설치하면
샌드박스 **시나리오** 창과 MCP 도구 `simulation_sdk_run`, `simulation_sdk_compare`, `simulation_sdk_examples`를
쓸 수 있습니다. 같은 솔버를 WebAssembly로 실행합니다. 자세한 내용은 [docs/studio-plugin.md](docs/studio-plugin.md)를 참고하세요.

## 로컬에서 실행

CMake 3.20 이상과 C++20 컴파일러를 사용하세요.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## 프로세스 시나리오

`aiverse-sim`은 시나리오 JSON(스키마 1, Hospital SDK와 같은 형식)을 읽고 JSON
보고서를 출력합니다. 시간은 원하는 단위의 정수이며, 필드 이름의 `Ms` 접미사는
호환성을 위해 유지합니다.

```sh
./build/aiverse-sim run examples/scenarios/help_desk.json
./build/aiverse-sim compare examples/scenarios/baseline.json \
    examples/scenarios/extra_counter.json --repeats 20 --seed 7
```

`help_desk.json`은 아래의 대학 도움 데스크를 시나리오로 표현한 것으로, 같은
대기 시간(평균 2)을 보고합니다. 비교에서는 방문자 24명이 접수대와 창구를
거치며, 창구 용량은 휴식 시간 동안 한 자리 줄어듭니다. 창구를 추가한 계획은
20번의 쌍 실행에서 평균 대기를 17단위 줄입니다. 합성 결과이며 예측이 아닙니다.

C++에서는 `Aiverse::SimulationScenario`를 링크하고
`<aiverse/simulation/scenario_json.hpp>`를 포함합니다(`parse_text`, `parse`,
`run`, `compare`). `parse_text`는 중복 키를 거부하고, `parse`는 알 수 없는 필드,
정수가 아닌 값, 솔버 한계를 벗어난 값을 `std::invalid_argument`로 거부합니다.
`<aiverse/simulation/process.hpp>`는 솔버를 `aiverse::simulation::process::lib`로
노출하고 `from_campus`로 도움 데스크 방문을 시나리오로 변환합니다. 테스트가 두
방식의 대기 시간이 같은지 확인합니다.

## 창고 인력 배치 실험

24분 교대 근무 중 통로 A에 대량 입고가 들어옵니다. 4~9분 동안 매분 요청 6건이
도착합니다. 추가 인력으로 통로가 가득 차는 것을 막을 수 있을까요? B는 균형을
유지하고, C는 4분 동안 서비스를 멈추며, D에는 주기적인 묶음이 들어옵니다.
빌드한 뒤 두 시나리오를 실행하세요.

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| 계획 | 입고 중 A의 서비스 한도 | A 밖 요청의 최고치 | A 밖에 요청이 있던 분 |
|---|---:|---:|---:|
| [기준](examples/warehouse.csv) | 3/분 | 8 | 6 |
| [인력 추가](examples/warehouse_staffed.csv) | 5/분 | 0 | 0 |

바뀌는 것은 A의 서비스 한도뿐입니다. 이 결과는 합성 시나리오를 설명하며, 실제
창고에서 측정한 성능이 아닙니다.

`<aiverse/simulation/warehouse.hpp>`를 포함하고
`aiverse::simulation::warehouse::Demand` 8~60행을 `simulate`에 전달하세요. 각
행에는 A~D 순서로 도착 수 4개와 서비스 한도 4개가 들어 있습니다. 각 통로는 빈
상태로 시작합니다. 모델은 매분 도착을 더하고 서비스 한도까지 처리한 뒤, 대기 중인
요청을 최대 10건까지 통로에 넣습니다. 나머지는 통로 앞에서 기다렸다가 다음
분으로 넘어갑니다. 통로가 가득 차도 요청은 사라지지 않습니다. 모든 수는 집계
값이며 개별 이동은 모델링하지 않습니다.

반환되는 행에는 `completed`, `queued`, `upstream`이 있습니다. 잘못된 기간이나
음수는 `std::invalid_argument`를 던집니다. `int` 범위를 넘는 대기 수는
`std::overflow_error`를 던집니다. 인자 두 개짜리 `write_csv(stream, plan)`은 행을
출력하기 전에 계획 전체를 검증합니다. Vision 호환 CSV
([스키마 v1](docs/csv-schema.md))는 0분부터 시작하며 헤더는 `minute,A,B,C,D`이고,
각 분이 끝날 때 통로 안의 대기열(0~10)만 담습니다. 값이 10인 통로에는 앞에서
기다리는 요청이 더 있을 수 있습니다. 데모는 그 요약을 표준 오류로 출력해 CSV에
들어가지 않게 합니다.

## 대학 도움 데스크

예시 방문은 0, 2, 4, 15분에 시작합니다. 서비스 시간은 각각 5, 4, 3, 2분입니다.
예상 출력:

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

세 번째 도착을 4분에서 9분으로 옮겨 보세요. 다시 실행하기 전에 어떤 대기 시간이
바뀔지 예측해 보세요.

### 도움 데스크 라이브러리 계약

헤더 전용 타깃 `Aiverse::Simulation`을 CMake의 `add_subdirectory`로 링크하거나,
프로젝트를 설치하고 `find_package(AiverseSimulation 0.3)`를 사용한 다음
`<aiverse/simulation/campus.hpp>`를 포함하세요.
함수 `aiverse::simulation::campus::simulate`는 방문의 span을 받습니다. 각 방문은
개점부터의 정수 분으로 도착 시각과 서비스 시간을 지정합니다. 직원 한 명이
학생을 순서대로 응대하며, 동시에 온 경우 입력 순서를 유지합니다. 휴식이나
중단은 없습니다. 대기 시간에는 서비스 시간이 포함되지 않습니다.

도착은 음수가 아니고 감소하지 않아야 합니다. 시간은 양수여야 합니다. 잘못된
값은 `std::invalid_argument`를 던집니다. 퇴장이 부호 있는 64비트 분 범위를 넘으면
`std::overflow_error`를 던집니다. 빈 날은 빈 대기 목록과 0인 요약 값을
반환합니다.

## 통로 집계 점유 픽스처

`./build/aisle_demo`를 실행하면 [예시 CSV](examples/aisle_load.csv)를
출력합니다. 독립 헤더 `<aiverse/simulation/aisle_load.hpp>`는
`aiverse::simulation::aisle_load::at(minute)`와 `write_csv(stream, minutes)`를
제공합니다. 각 행은 0분부터 시작하며 0 이상 10 이하의 합성 값 4개를 기록합니다.
픽스처는 24분마다 반복됩니다. A는 완만한 증가와 감소, B는 일정한 기준값, C는
4분간의 급증, D는 번갈아 바뀌는 부하입니다. 값은 개별 엔터티나 이동 없이 직접
생성됩니다. 이 인위적인 패턴은 예측 동작을 시험하기 위한 것이며 실제 창고의
정확도를 뜻하지 않습니다.

## 라이선스

MIT. [LICENSE](LICENSE)를 참고하세요.
