<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/on-dark.svg">
  <img src="docs/brand/on-light.svg" width="540" alt="Simulation SDK for AIVERSE ENGINE">
</picture>

[English](README.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · **Português** · [日本語](README.ja.md) · [한국어](README.ko.md) · [简体中文](README.zh-CN.md)

# AIVERSE Simulation SDK

Um kit de ferramentas em C++20 para experimentos com filas e processos,
compartilhado pela família de SDKs AIVERSE. Ele tem duas camadas:

- **Modelos didáticos** ([`Aiverse::Simulation`](docs/ecs-scenarios.md)): cabeçalhos com o ECS do AIVERSE.
  O mundo do motor mantém o estado de cada balcão e corredor. Compare dois planos de equipe de um armazém com contagens
  agregadas de pedidos ou explore um único balcão de atendimento universitário.
- **Cenários de processos** (`Aiverse::SimulationScenario`, `aiverse-sim`): um
  formato de cenário JSON e uma ferramenta de linha de comando sobre o solver de
  eventos discretos do motor AIVERSE `aiverse::lib::process` (pools de
  recursos, calendários de capacidade, prioridades, comparações pareadas). O
  solver não é copiado aqui: `engine.lock.json` fixa a revisão do motor e o
  CMake baixa esses cabeçalhos verificando cada SHA-256. Defina `AIVERSE_ROOT`
  com um checkout do AIVERSE para usá-los no lugar e compilar sem rede, ou
  `-DAIVERSE_SIMULATION_WITH_PROCESS=OFF` para compilar só os modelos
  didáticos.

O Simulation SDK também é um plugin do AIVERSE Studio (Studio `>=4.0.0 <5.1.0`): instale o
**Simulation SDK** pelo [catálogo](https://github.com/chromealex/AIVERSE-PACKAGES/tree/main/plugins) para ter a
janela **Cenários** em sandbox e as ferramentas MCP `simulation_sdk_run`, `simulation_sdk_compare` e
`simulation_sdk_examples`. Elas executam o mesmo solver em WebAssembly. Veja [docs/studio-plugin.md](docs/studio-plugin.md).

## Executar localmente

Use CMake 3.20 ou mais recente e um compilador C++20.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## Cenários de processos

`aiverse-sim` lê JSON de cenário (esquema 1, o formato do Hospital SDK) e
imprime um relatório JSON. Os tempos são inteiros na unidade que você escolher;
o sufixo `Ms` nos nomes dos campos é mantido por compatibilidade.

```sh
./build/aiverse-sim run examples/scenarios/help_desk.json
./build/aiverse-sim compare examples/scenarios/baseline.json \
    examples/scenarios/extra_counter.json --repeats 20 --seed 7
```

`help_desk.json` é o balcão de atendimento universitário descrito abaixo,
expresso como cenário; ele informa as mesmas esperas (média 2). A comparação
envia 24 visitantes por uma recepção e um guichê cuja capacidade cai uma vaga
durante uma pausa. O plano com guichê extra reduz a espera média em 17 unidades
em 20 execuções pareadas. São resultados sintéticos, não previsões.

Em C++, vincule `Aiverse::SimulationScenario` e inclua
`<aiverse/simulation/scenario_json.hpp>`: `parse_text`, `parse`, `run` e
`compare`. `parse_text` rejeita chaves duplicadas; `parse` rejeita campos
desconhecidos, valores não inteiros e valores fora dos limites do solver com
`std::invalid_argument`. `<aiverse/simulation/process.hpp>` expõe o solver como
`aiverse::simulation::process::lib` e converte as visitas ao balcão em um
cenário com `from_campus`. Um teste verifica que ambos dão esperas idênticas.

## Experimento de equipe em armazém

Um turno de 24 minutos recebe uma grande entrega no corredor A. Durante os
minutos 4–9 chegam seis pedidos por minuto. Uma equipe extra impede que o
corredor fique cheio? B continua equilibrado, C pausa o atendimento por quatro
minutos e D recebe lotes periódicos. Depois de compilar, execute os dois
cenários:

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| Plano | Limite de atendimento em A durante a entrega | Pico de pedidos fora de A | Minutos com pedidos fora de A |
|---|---:|---:|---:|
| [Base](examples/warehouse.csv) | 3/min | 8 | 6 |
| [Equipe extra](examples/warehouse_staffed.csv) | 5/min | 0 | 0 |

Só o limite de atendimento em A muda. Esses resultados descrevem o cenário
sintético, não o desempenho medido de um armazém.

Inclua `<aiverse/simulation/warehouse.hpp>` e passe de 8 a 60 linhas de
`aiverse::simulation::warehouse::Demand` para `simulate`. Cada linha contém
quatro chegadas e quatro limites de atendimento na ordem A–D. Cada corredor
começa vazio. A cada minuto o modelo soma as chegadas, conclui até o limite de
atendimento e então coloca no máximo dez pedidos pendentes no corredor. Os
demais esperam antes de entrar e passam para o minuto seguinte. Nenhum pedido
desaparece quando um corredor enche. Todas as contagens são agregadas. Não há
modelagem de movimento individual.

As linhas retornadas expõem `completed`, `queued` e `upstream`. Horizontes
inválidos e contagens negativas lançam `std::invalid_argument`. Pendências além
do intervalo de `int` lançam `std::overflow_error`. A versão de dois argumentos
`write_csv(stream, plan)` valida o plano inteiro antes de emitir linhas. Seu CSV
compatível com o Vision ([esquema v1](docs/csv-schema.md)) começa no minuto 0
com o cabeçalho `minute,A,B,C,D` e contém só as filas dentro do corredor no fim
de cada minuto (0–10). Um corredor com 10 pode ter mais pedidos esperando antes
de entrar. A demo imprime esse resumo na saída de erro padrão para que ele fique
fora do CSV.

## Balcão de atendimento universitário

As visitas de exemplo chegam nos minutos 0, 2, 4 e 15. O atendimento leva 5, 4,
3 e 2 minutos, respectivamente. Saída esperada:

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

Tente mover a terceira chegada do minuto 4 para o minuto 9. Antes de executar o
exemplo de novo, preveja quais esperas vão mudar.

### Contrato da biblioteca do balcão

Vincule o alvo somente de cabeçalhos `Aiverse::Simulation` com
`add_subdirectory` do CMake, ou instale o projeto e use
`find_package(AiverseSimulation 0.3)`; depois inclua
`<aiverse/simulation/campus.hpp>`.
A função `aiverse::simulation::campus::simulate` recebe um span de visitas.
Cada visita informa a chegada e a duração do atendimento em minutos inteiros a
partir da abertura. Uma pessoa atende os estudantes em ordem, preservando a
ordem de entrada em caso de empate. Não há pausas nem interrupções. A espera não
inclui o tempo de atendimento.

As chegadas devem ser não negativas e não decrescentes. As durações devem ser
positivas. Valores inválidos lançam `std::invalid_argument`. Uma saída além do
intervalo de minutos de 64 bits com sinal lança `std::overflow_error`. Um dia
vazio retorna uma lista de esperas vazia e valores de resumo zerados.

## Fixture de ocupação agregada dos corredores

Execute `./build/aisle_demo` para imprimir [o CSV de exemplo](examples/aisle_load.csv).
O cabeçalho independente `<aiverse/simulation/aisle_load.hpp>` fornece
`aiverse::simulation::aisle_load::at(minute)` e `write_csv(stream, minutes)`.
Cada linha registra quatro contagens sintéticas de 0 a 10, inclusive, a partir
do minuto 0. O fixture se repete a cada 24 minutos. A sobe e desce aos poucos, B
é uma base constante, C um pico de quatro minutos e D uma carga alternada. As
contagens são geradas diretamente, sem entidades individuais nem movimento.
Esses padrões artificiais testam o comportamento da previsão, não a precisão em
um armazém real.

## Licença

MIT. Veja [LICENSE](LICENSE).
