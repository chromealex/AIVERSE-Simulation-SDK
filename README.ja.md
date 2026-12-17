<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/on-dark.svg">
  <img src="docs/brand/on-light.svg" width="540" alt="Simulation SDK for AIVERSE ENGINE">
</picture>

[English](README.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Português](README.pt-BR.md) · **日本語** · [한국어](README.ko.md) · [简体中文](README.zh-CN.md)

# AIVERSE Simulation SDK

待ち行列とプロセスの実験のための C++20 ツールキットで、AIVERSE SDK ファミリーで
共有されています。2 つの層があります。

- **学習用モデル**（[`Aiverse::Simulation`](docs/ecs-scenarios.md)）：AIVERSE ECS を使うヘッダーのみのライブラリです。
  各窓口と各通路の状態をエンジンのワールドに保存します。倉庫の 2 つの人員計画を集計されたリクエスト数で比較したり、
  大学のヘルプデスク 1 か所を調べたりできます。
- **プロセスシナリオ**（`Aiverse::SimulationScenario`、`aiverse-sim`）：AIVERSE
  エンジンの離散事象ソルバー `aiverse::lib::process`（リソースプール、容量
  カレンダー、優先度、ペア比較）の上に構築された JSON シナリオ形式と
  コマンドラインツールです。ソルバーはここにコピーしません。`engine.lock.json`
  がエンジンのリビジョンを固定し、CMake がそのヘッダーを取得して各 SHA-256 を
  検証します。`AIVERSE_ROOT` に AIVERSE のチェックアウトを指定するとその場の
  ヘッダーを使ってオフラインでビルドでき、
  `-DAIVERSE_SIMULATION_WITH_PROCESS=OFF` にすると学習用モデルだけをビルドします。

Simulation SDK は AIVERSE Studio のプラグインでもあります（Studio `>=4.0.0 <5.1.0`）。
[カタログ](https://github.com/chromealex/AIVERSE-PACKAGES/tree/main/plugins) から **Simulation SDK** を
インストールすると、サンドボックス化された **シナリオ** ウィンドウと MCP ツール `simulation_sdk_run`、
`simulation_sdk_compare`、`simulation_sdk_examples` が使えます。同じソルバーを WebAssembly で実行します。
詳しくは [docs/studio-plugin.md](docs/studio-plugin.md) を参照してください。

## ローカルで実行する

CMake 3.20 以降と C++20 コンパイラーを使います。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## プロセスシナリオ

`aiverse-sim` はシナリオ JSON（スキーマ 1、Hospital SDK と同じ形式）を読み込み、
JSON のレポートを出力します。時間は任意の単位の整数で、フィールド名の `Ms`
接尾辞は互換性のために残しています。

```sh
./build/aiverse-sim run examples/scenarios/help_desk.json
./build/aiverse-sim compare examples/scenarios/baseline.json \
    examples/scenarios/extra_counter.json --repeats 20 --seed 7
```

`help_desk.json` は下で説明する大学のヘルプデスクをシナリオとして表したもので、
同じ待ち時間（平均 2）を報告します。比較では 24 人の来訪者が受付と窓口を
通過し、窓口の容量は休憩中に 1 枠減ります。窓口を追加する計画では、20 回の
ペア実行で平均待ち時間が 17 単位短くなります。これは合成データの結果であり、
予測ではありません。

C++ からは `Aiverse::SimulationScenario` をリンクし、
`<aiverse/simulation/scenario_json.hpp>` をインクルードします（`parse_text`、
`parse`、`run`、`compare`）。`parse_text` は重複キーを拒否し、`parse` は未知の
フィールド、整数以外の値、ソルバーの上限を超える値を `std::invalid_argument`
で拒否します。`<aiverse/simulation/process.hpp>` はソルバーを
`aiverse::simulation::process::lib` として公開し、`from_campus` でヘルプデスク
の来訪をシナリオに変換します。両者の待ち時間が一致することをテストで確認して
います。

## 倉庫の人員配置実験

24 分のシフトで通路 A に大口の入荷があります。4〜9 分の間、毎分 6 件の
リクエストが届きます。追加の人員で通路が満杯になるのを防げるでしょうか。
B は均衡を保ち、C は 4 分間サービスを止め、D には周期的なまとまりが届きます。
ビルド後に両方のシナリオを実行します。

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| 計画 | 入荷中の A のサービス上限 | A の外のリクエストのピーク | A の外にリクエストがあった分数 |
|---|---:|---:|---:|
| [基準](examples/warehouse.csv) | 3/分 | 8 | 6 |
| [増員](examples/warehouse_staffed.csv) | 5/分 | 0 | 0 |

変わるのは A のサービス上限だけです。これらの結果は合成シナリオを表すもので、
実際の倉庫の測定値ではありません。

`<aiverse/simulation/warehouse.hpp>` をインクルードし、
`aiverse::simulation::warehouse::Demand` を 8〜60 行 `simulate` に渡します。
各行には A〜D の順に 4 つの到着数と 4 つのサービス上限が入ります。各通路は空の
状態から始まります。モデルは毎分、到着を加え、サービス上限まで処理し、その後
待機中のリクエストを最大 10 件まで通路に入れます。残りは通路の手前で待ち、
次の分に持ち越されます。通路が満杯でもリクエストは消えません。数はすべて集計値
で、個々の移動はモデル化しません。

返される行には `completed`、`queued`、`upstream` があります。無効な期間や負の
数は `std::invalid_argument` を送出します。`int` の範囲を超える待機数は
`std::overflow_error` を送出します。2 引数の `write_csv(stream, plan)` は行を
出力する前に計画全体を検証します。Vision 互換の CSV
（[スキーマ v1](docs/csv-schema.md)）は分 0 から始まり、ヘッダーは
`minute,A,B,C,D` で、各分の終わりの通路内の待ち行列（0〜10）だけを含みます。
値が 10 の通路では、手前にさらにリクエストが待っている場合があります。デモは
その概要を標準エラー出力に書き、CSV には含めません。

## 大学のヘルプデスク

例の来訪は 0、2、4、15 分に始まります。サービス時間はそれぞれ 5、4、3、2 分
です。期待される出力：

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

3 番目の到着を 4 分から 9 分に動かしてみてください。再実行する前に、どの待ち
時間が変わるか予想しましょう。

### ヘルプデスク ライブラリの契約

ヘッダーオンリーのターゲット `Aiverse::Simulation` を CMake の
`add_subdirectory` でリンクするか、プロジェクトをインストールして
`find_package(AiverseSimulation 0.3)` を使い、
`<aiverse/simulation/campus.hpp>` をインクルードします。
関数 `aiverse::simulation::campus::simulate` は来訪の span を受け取ります。
各来訪は開店からの整数分で到着時刻とサービス時間を指定します。担当者 1 人が
学生を順に対応し、同時の場合は入力順を保ちます。休憩や中断はありません。待ち
時間にサービス時間は含みません。

到着は負でなく、減少しない必要があります。時間は正である必要があります。無効
な値は `std::invalid_argument` を送出します。退出が符号付き 64 ビットの分の
範囲を超えると `std::overflow_error` を送出します。空の日は空の待ち時間リストと
ゼロの集計値を返します。

## 通路の集計占有フィクスチャ

`./build/aisle_demo` を実行すると [サンプル CSV](examples/aisle_load.csv) を
出力します。独立したヘッダー `<aiverse/simulation/aisle_load.hpp>` は
`aiverse::simulation::aisle_load::at(minute)` と `write_csv(stream, minutes)`
を提供します。各行は分 0 から始まり、0 以上 10 以下の合成値を 4 つ記録します。
フィクスチャは 24 分ごとに繰り返します。A は緩やかな増減、B は一定の基準値、
C は 4 分間の急増、D は交互の負荷です。値は個々のエンティティや移動なしに直接
生成されます。これらの人工的なパターンは予測の挙動を試すもので、実際の倉庫で
の精度を示すものではありません。

## ライセンス

MIT。[LICENSE](LICENSE) を参照してください。
