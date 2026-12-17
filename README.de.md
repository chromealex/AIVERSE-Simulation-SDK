<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/on-dark.svg">
  <img src="docs/brand/on-light.svg" width="540" alt="Simulation SDK for AIVERSE ENGINE">
</picture>

[English](README.md) · [Русский](README.ru.md) · **Deutsch** · [Español](README.es.md) · [Français](README.fr.md) · [Português](README.pt-BR.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [简体中文](README.zh-CN.md)

# AIVERSE Simulation SDK

Ein C++20-Werkzeugkasten für Warteschlangen- und Prozessexperimente, den die
AIVERSE-SDK-Familie gemeinsam nutzt. Er hat zwei Ebenen:

- **Lernmodelle** ([`Aiverse::Simulation`](docs/ecs-scenarios.md)): Header mit AIVERSE ECS.
  Die Engine-Welt speichert den Zustand jedes Schalters und jedes Lagergangs.
  Vergleichen Sie zwei Personalpläne eines Lagers anhand aggregierter
  Auftragszahlen oder untersuchen Sie einen einzelnen Uni-Helpdesk.
- **Prozessszenarien** (`Aiverse::SimulationScenario`, `aiverse-sim`): ein
  JSON-Szenarioformat und ein Kommandozeilenwerkzeug auf dem
  ereignisdiskreten Solver der AIVERSE-Engine `aiverse::lib::process`
  (Ressourcenpools, Kapazitätskalender, Prioritäten, gepaarte Vergleiche). Der
  Solver wird hier nicht kopiert: `engine.lock.json` fixiert die Engine-Revision,
  CMake lädt diese Header und prüft jeden SHA-256. Setzen Sie `AIVERSE_ROOT` auf
  einen AIVERSE-Checkout, um sie direkt und offline zu nutzen, oder
  `-DAIVERSE_SIMULATION_WITH_PROCESS=OFF`, um nur die Lernmodelle zu bauen.

Das Simulation SDK ist auch ein Plugin für AIVERSE Studio (Studio `>=4.0.0 <5.1.0`): Installieren Sie
**Simulation SDK** aus dem [Katalog](https://github.com/chromealex/AIVERSE-PACKAGES/tree/main/plugins), um das
sandboxed Fenster **Szenarien** und die MCP-Werkzeuge `simulation_sdk_run`, `simulation_sdk_compare` und
`simulation_sdk_examples` zu erhalten. Sie nutzen denselben Solver in WebAssembly. Siehe [docs/studio-plugin.md](docs/studio-plugin.md).

## Lokal ausführen

Verwenden Sie CMake 3.20 oder neuer und einen C++20-Compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## Prozessszenarien

`aiverse-sim` liest Szenario-JSON (Schema 1, das Format des Hospital SDK) und
gibt einen JSON-Bericht aus. Zeiten sind ganze Zahlen in einer Einheit Ihrer
Wahl; das Suffix `Ms` in Feldnamen bleibt aus Kompatibilitätsgründen.

```sh
./build/aiverse-sim run examples/scenarios/help_desk.json
./build/aiverse-sim compare examples/scenarios/baseline.json \
    examples/scenarios/extra_counter.json --repeats 20 --seed 7
```

`help_desk.json` ist der unten beschriebene Uni-Helpdesk als Szenario; es meldet
dieselben Wartezeiten (Mittel 2). Der Vergleich schickt 24 Besucher durch eine
Annahme und einen Schalter, dessen Kapazität in der Pause um einen Platz sinkt.
Der Plan mit zusätzlichem Schalter senkt die mittlere Wartezeit über 20
gepaarte Läufe um 17 Einheiten. Das sind synthetische Ergebnisse, keine
Prognosen.

In C++ verlinken Sie `Aiverse::SimulationScenario` und binden
`<aiverse/simulation/scenario_json.hpp>` ein: `parse_text`, `parse`, `run` und
`compare`. `parse_text` lehnt doppelte Schlüssel ab; `parse` lehnt unbekannte
Felder, Nicht-Ganzzahlen und Werte außerhalb der Solver-Grenzen mit
`std::invalid_argument` ab. `<aiverse/simulation/process.hpp>` stellt den Solver
als `aiverse::simulation::process::lib` bereit und wandelt Helpdesk-Besuche mit
`from_campus` in ein Szenario um. Ein Test prüft, dass beide dieselben
Wartezeiten liefern.

## Experiment zur Lagerbesetzung

Eine 24-minütige Schicht erhält eine Großlieferung in Gang A. In den Minuten 4–9
kommen jede Minute sechs Aufträge an. Verhindert zusätzliches Personal, dass
der Gang vollläuft? B bleibt ausgeglichen, C pausiert den Service vier Minuten
lang und D erhält periodische Schübe. Führen Sie nach dem Bauen beide Szenarien
aus:

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| Plan | Servicegrenze in A während der Lieferung | Spitze der Aufträge außerhalb von A | Minuten mit Aufträgen außerhalb von A |
|---|---:|---:|---:|
| [Basis](examples/warehouse.csv) | 3/min | 8 | 6 |
| [Mehr Personal](examples/warehouse_staffed.csv) | 5/min | 0 | 0 |

Nur die Servicegrenze in A ändert sich. Die Ergebnisse beschreiben das
synthetische Szenario, keine gemessene Lagerleistung.

Binden Sie `<aiverse/simulation/warehouse.hpp>` ein und übergeben Sie 8–60
Zeilen `aiverse::simulation::warehouse::Demand` an `simulate`. Jede Zeile enthält
vier Zugänge und vier Servicegrenzen in der Reihenfolge A–D. Jeder Gang beginnt
leer. Jede Minute fügt das Modell Zugänge hinzu, erledigt bis zur Servicegrenze
und lässt dann höchstens zehn offene Aufträge in den Gang. Die übrigen warten
davor und gehen in die nächste Minute über. Wenn ein Gang voll ist, gehen keine
Aufträge verloren. Alle Zahlen sind aggregiert. Einzelbewegungen werden nicht
modelliert.

Die zurückgegebenen Zeilen enthalten `completed`, `queued` und `upstream`.
Ungültige Horizonte und negative Zahlen lösen `std::invalid_argument` aus.
Offene Aufträge jenseits des Bereichs von `int` lösen `std::overflow_error` aus.
Das zweistellige `write_csv(stream, plan)` prüft den ganzen Plan, bevor es Zeilen
schreibt. Sein Vision-kompatibles CSV ([Schema v1](docs/csv-schema.md)) beginnt
bei Minute 0 mit dem Kopf `minute,A,B,C,D` und enthält nur die Warteschlangen im
Gang am Minutenende (0–10). Ein Gang mit 10 kann davor weitere Aufträge haben.
Die Demo gibt deren Zusammenfassung auf der Standardfehlerausgabe aus, damit sie
nicht im CSV landet.

## Uni-Helpdesk

Die Beispielbesuche beginnen in den Minuten 0, 2, 4 und 15. Der Service dauert
jeweils 5, 4, 3 und 2 Minuten. Erwartete Ausgabe:

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

Verschieben Sie den dritten Besuch von Minute 4 auf Minute 9. Sagen Sie vor dem
erneuten Ausführen voraus, welche Wartezeiten sich ändern.

### Vertrag der Helpdesk-Bibliothek

Verlinken Sie das Header-only-Ziel `Aiverse::Simulation` über CMakes
`add_subdirectory` oder installieren Sie das Projekt und verwenden Sie
`find_package(AiverseSimulation 0.3)`; binden Sie dann
`<aiverse/simulation/campus.hpp>` ein.
Die Funktion `aiverse::simulation::campus::simulate` nimmt einen Span von
Besuchen. Jeder Besuch gibt Ankunft und Servicedauer in ganzen Minuten ab
Öffnung an. Eine Person bedient die Studierenden der Reihe nach; bei Gleichstand
bleibt die Eingabereihenfolge erhalten. Es gibt keine Pausen oder
Unterbrechungen. Die Wartezeit schließt die Servicezeit nicht ein.

Ankünfte müssen nichtnegativ und nicht fallend sein. Dauern müssen positiv sein.
Ungültige Werte lösen `std::invalid_argument` aus. Ein Abgang jenseits des
vorzeichenbehafteten 64-Bit-Minutenbereichs löst `std::overflow_error` aus. Ein
leerer Tag liefert eine leere Liste von Wartezeiten und Nullwerte.

## Fixture für aggregierte Gangbelegung

Führen Sie `./build/aisle_demo` aus, um [das Beispiel-CSV](examples/aisle_load.csv)
auszugeben. Der eigenständige Header `<aiverse/simulation/aisle_load.hpp>` bietet
`aiverse::simulation::aisle_load::at(minute)` und `write_csv(stream, minutes)`.
Jede Zeile enthält vier synthetische Zahlen von 0 bis einschließlich 10, ab
Minute 0. Das Fixture wiederholt sich alle 24 Minuten. A steigt und fällt
allmählich, B ist eine konstante Basis, C ein vierminütiger Anstieg und D eine
wechselnde Last. Die Zahlen werden direkt erzeugt, ohne Einzelobjekte oder
Bewegung. Diese künstlichen Muster testen das Prognoseverhalten, nicht die
Genauigkeit in einem echten Lager.

## Lizenz

MIT. Siehe [LICENSE](LICENSE).
