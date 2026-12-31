# Genesis · Particle Life

Vier Arten von Lichtpunkten bilden Kolonien, verfolgen einander und weichen deinem Mauszeiger aus. Die Simulation läuft lokal, ohne Server oder externe Assets.

![Genesis im Orbit-Modus](preview.jpg)

## Start unter Windows 10 oder 11 (x64)

[Genesis-Windows-x64.zip herunterladen](https://raw.githubusercontent.com/DEXRAY/bloodDemo/main/Genesis-Windows-x64.zip), komplett entpacken und **Genesis.exe** mit der danebenliegenden **genesis_core.dll** starten. Das enthaltene Build ist ein unsignierter, unter Linux mit Blood 0.0.28 und Zig/MinGW crosskompilierter Prototyp. Die Windows-Laufzeit ist noch unbestätigt.

**Alternativ** die enthaltene **Genesis.html** per Doppelklick in Edge, Firefox oder Chrome öffnen. [Einzelne HTML-Datei](https://raw.githubusercontent.com/DEXRAY/bloodDemo/main/Genesis.html) über „Link speichern unter“ herunterladen. Die Blood-Physik ist als WebAssembly eingebettet. Diese Variante wurde in Chromium getestet.

## Ausprobieren

Mit **2** entstehen farblich getrennte Zellen. Ziehe einige mit der linken Maustaste zusammen und schalte auf **3**. Die Arten beginnen sich zyklisch zu jagen. Mit **4** würfelst du alle 16 Wechselwirkungen neu.

| Eingabe | Funktion |
|---|---|
| 1 / 2 / 3 / 4 | Orbit / Zellen / Jagd / Zufall |
| Linke / rechte Maustaste halten | Anziehen / abstoßen |
| Leertaste | Pause oder weiter |
| R | Neue Teilchenverteilung, Regeln behalten |
| H | Bedienelemente ein- oder ausblenden |
| F11 | Vollbild |
| Esc | Native Anwendung beenden |

Die Browser-Version bietet zusätzlich einen Temporegler und Touch-Steuerung zum Anziehen.

## Aufbau

- **main.blood** berechnet ein periodisches 1280 × 720 Feld. Eine räumliche Unterteilung in 32 × 18 Zellen begrenzt die Nachbarsuche auf neun Zellen pro Teilchen. Pro Nachbarzelle werden bis zu 24 Partikel exakt berücksichtigt. Bei größerer Belegung wählt die Simulation 24 Vertreter aus getrennten Abschnitten der Zellliste und gewichtet ihren Beitrag nach der Belegung. Das begrenzt die Arbeit auf maximal 216 Kandidaten pro Partikel. In dichten Gruppen können die Bahnen deshalb anders verlaufen. Innerhalb von acht Einheiten stoßen sich alle Arten ab. Bis zur Reichweite von 40 gilt eine gerichtete 4 × 4 Matrix. Positionen ändern sich erst nach dem letzten Geschwindigkeitsupdate.
- **windows.c** ist der Win32-Host mit CPU-Rendering, Eingabe und 5.600 Teilchen. Die Anzeige zählt Simulationsschritte pro Sekunde.
- **web.html** ist die Canvas-Vorlage mit 3.600 Teilchen und eigenen Leuchteffekten. Die Verteilung beim Start unterscheidet sich von der nativen Fassung.
- **.agents/skills/blood** enthält den [Blood-Skill v0.0.28](https://github.com/anomalyco/blood/tree/v0.0.28/skills/blood) und die MIT-Lizenz von Anomaly.

## Selbst bauen

Für Windows mit PowerShell 7, Blood 0.0.28, Clang 16+, lld-link und Visual Studio C++ Build Tools samt Windows SDK im Developer-Terminal ausführen.

```powershell
./build.ps1
```

Der Windows-Workflow kompiliert aus den Quellen mit MSVC-kompatibler Toolchain, prüft die DLL mit 60 Simulationsschritten und stellt bei Erfolg das Artefakt unter [Actions](https://github.com/DEXRAY/bloodDemo/actions/workflows/windows.yml) bereit. Das eingecheckte ZIP ist ein separater Snapshot.

Für die Browser-Version mit Blood 0.0.28, Clang, wasm-ld, Python 3 und Node.js im Projektverzeichnis ausführen.

```sh
blood check
blood test
blood lint
blood build --release --target wasm32 --emit cdylib -o core.wasm
python pack.py core.wasm
node smoke.mjs
```

Der Test prüft die eingebettete WebAssembly-Version an der Feldgrenze und über 120 Schritte mit wechselnder Mauskraft.


## Performance und Spuren

Die Windows-Version überspringt bei Überlastung verpasste Zeitschritte. So wird die Eingabe nicht durch eine Folge unsichtbarer Zwischenbilder blockiert. Die Spuren blenden pro Farbkanal vollständig bis Schwarz aus.

Mit `python benchmark.py dist/genesis_core.dll` lassen sich nach dem Build vier definierte Verteilungen von 5.600 Teilchen messen. Bei mehreren Bibliothekspfaden werden diese nacheinander getestet. Angezeigt wird der Median aus sieben einzelnen Simulationsschritten bei gleicher Ausgangslage mit aktiver Mausanziehung. Darstellung und Fensterverwaltung sind in der Messung ausgenommen.
